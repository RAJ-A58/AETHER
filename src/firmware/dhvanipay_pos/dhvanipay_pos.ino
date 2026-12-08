/*
 * DhvaniPay — Offline Dual-Band Acoustic & Biometric CBDC (e-Rupee) Micro-POS
 * ============================================================================
 * Target Board : ESP32 38-Pin Dev Board (Dual-Core 240 MHz)
 * Team         : DEADCODE (VNIT Nagpur) — SciX India Hackathon Stage 2
 *
 * Pinout (Synced with docs/STAGE2_HARDWARE_AND_BUILD_GUIDE.md @ commit 8aada90):
 *   - MAX9814 / MAX4466 Mic OUT : GPIO 34 (ADC1_CH6 - Wi-Fi safe)
 *   - R307 Fingerprint UART2    : RX = GPIO 16, TX = GPIO 17 (57,600 baud)
 *   - 16x2 I2C LCD (PCF8574)    : SDA = GPIO 21, SCL = GPIO 22 (0x27 or 0x3F)
 *   - 4x4 Keypad Rows           : GPIO 13, 14, 27, 26
 *   - 4x4 Keypad Cols           : GPIO 18, 33, 32, 4   (C1 moved to GPIO 18)
 *   - DAC Audio / Buzzer Out    : GPIO 25 (DAC1 - supports sine-wave tones)
 *   - Green LED (Approved)      : GPIO 19
 *   - Red LED (Rejected/Error)  : GPIO 23
 *
 * Required Arduino Libraries:
 *   1. Adafruit Fingerprint Sensor Library
 *   2. LiquidCrystal_I2C
 *   3. Keypad (by Mark Stanley, Alexander Brevig)
 *   (WiFi.h, HTTPClient.h, Preferences.h, mbedtls/sha256.h are built into ESP32 core)
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Adafruit_Fingerprint.h>
#include <Preferences.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <math.h>

// ===================== USER CONFIGURATION =====================
const char* WIFI_SSID      = "YOUR_HOTSPOT_SSID";
const char* WIFI_PASS      = "YOUR_HOTSPOT_PASS";
const char* SYNC_SERVER    = "http://192.168.1.100:5055/api/sync";
const char* MERCHANT_ID    = "KIRANA_NAGPUR_01";
const char* WALKIN_PIN     = "1234"; // Offline fallback PIN for non-enrolled visitors

// Set to 1 to test without R307/Mic (inject hex packet via Serial Monitor)
#define MOCK_SIM_MODE 0

// ===================== PIN DEFINITIONS ========================
#define MIC_ADC_PIN   34
#define R307_RX_PIN   16
#define R307_TX_PIN   17
#define DAC_AUDIO_PIN 25
#define LED_GREEN_PIN 19
#define LED_RED_PIN   23

// ===================== PERIPHERALS ============================
LiquidCrystal_I2C lcd(0x27, 16, 2);
HardwareSerial fpSerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fpSerial);
Preferences nvs;

const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {13, 14, 27, 26};
byte colPins[COLS] = {18, 33, 32, 4}; // C1 = GPIO 18 per Laksh's pinout
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ===================== AUDIO DSP CONSTANTS ====================
#define SAMPLE_RATE_HZ 44100
#define BIT_DURATION_MS 20
#define SAMPLES_PER_BIT ((SAMPLE_RATE_HZ * BIT_DURATION_MS) / 1000) // 882 samples
#define F_T1_0 18500.0f
#define F_T1_1 19500.0f
#define F_T2_0  3200.0f
#define F_T2_1  4000.0f

// ===================== LEDGER & ANTI-REPLAY ===================
struct OfflineReceipt {
  uint32_t seqMerchant;
  char     payerId[20];
  uint16_t seqPayer;
  uint16_t amount;
  char     authType[6]; // "R307" or "PIN"
  char     challenge[6];
};

#define MAX_BATCH_RECEIPTS 32
#define SPENT_RING_SIZE    64

OfflineReceipt batchReceipts[MAX_BATCH_RECEIPTS];
uint8_t  batchCount = 0;
uint32_t seqMerchant = 0;
uint32_t merchantBalance = 0;

uint16_t spentSeqRing[SPENT_RING_SIZE];
uint8_t  spentRingIdx = 0;

// Cross-core audio capture shared state
volatile bool listenActive = false;
volatile bool packetReady  = false;
volatile uint32_t lastDecodeMs = 0;
char lastBandUsed[12] = "NONE";
uint8_t decodedPacket[7]; // [0xAA][AMT][SEQ_H][SEQ_L][CHAL_H][CHAL_L][CRC8]

// ===================== HELPER FUNCTIONS =======================
uint8_t computeCRC8(const uint8_t* data, size_t len) {
  uint8_t crc = 0x00;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      crc = (crc & 0x80) ? ((crc << 1) ^ 0x07) : (crc << 1);
    }
  }
  return crc;
}

void playSineToneDAC(float freqHz, uint16_t durationMs) {
  // Uses ESP32 DAC1 on GPIO 25 to generate clean sine-wave tones
  const uint32_t steps = (uint32_t)durationMs * 20; // 20 kHz DAC update
  const float twoPiF = 2.0f * 3.14159265f * freqHz;
  for (uint32_t i = 0; i < steps; i++) {
    float t = (float)i / 20000.0f;
    uint8_t val = (uint8_t)(127.0f + 100.0f * sinf(twoPiF * t));
    dacWrite(DAC_AUDIO_PIN, val);
    delayMicroseconds(50);
  }
  dacWrite(DAC_AUDIO_PIN, 128);
}

void feedbackSuccess() {
  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(LED_RED_PIN, LOW);
  playSineToneDAC(1800.0f, 180);
  delay(50);
  playSineToneDAC(2400.0f, 220);
  delay(800);
  digitalWrite(LED_GREEN_PIN, LOW);
}

void feedbackError() {
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_RED_PIN, HIGH);
  for (int i = 0; i < 3; i++) {
    playSineToneDAC(600.0f, 120);
    delay(80);
  }
  delay(700);
  digitalWrite(LED_RED_PIN, LOW);
}

void lcdShow(const char* line0, const char* line1) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line0);
  lcd.setCursor(0, 1);
  lcd.print(line1);
}

bool isSeqAlreadySpent(uint16_t seq) {
  for (int i = 0; i < SPENT_RING_SIZE; i++) {
    if (spentSeqRing[i] == seq) return true;
  }
  return false;
}

void recordSpentSeq(uint16_t seq) {
  spentSeqRing[spentRingIdx] = seq;
  spentRingIdx = (spentRingIdx + 1) % SPENT_RING_SIZE;
}

// ===================== GOERTZEL DSP (CORE 1) ==================
float goertzelMagSq(const int16_t* samples, int N, float targetFreq) {
  float k = (0.5f + ((N * targetFreq) / (float)SAMPLE_RATE_HZ));
  float omega = (2.0f * 3.14159265f * k) / (float)N;
  float coeff = 2.0f * cosf(omega);
  float q0 = 0, q1 = 0, q2 = 0;
  for (int i = 0; i < N; i++) {
    q0 = coeff * q1 - q2 + (float)samples[i];
    q2 = q1;
    q1 = q0;
  }
  return q1 * q1 + q2 * q2 - q1 * q2 * coeff;
}

int readBitFromAudioWindow(float* outPeakPower = nullptr, bool* outIsTier1 = nullptr) {
  static int16_t buf[SAMPLES_PER_BIT];
  uint32_t periodUs = 1000000UL / SAMPLE_RATE_HZ;
  uint32_t nextT = micros();
  for (int i = 0; i < SAMPLES_PER_BIT; i++) {
    while ((int32_t)(micros() - nextT) < 0) {}
    nextT += periodUs;
    buf[i] = (int16_t)analogRead(MIC_ADC_PIN) - 2048;
  }
  float pT1_0 = goertzelMagSq(buf, SAMPLES_PER_BIT, F_T1_0);
  float pT1_1 = goertzelMagSq(buf, SAMPLES_PER_BIT, F_T1_1);
  float pT2_0 = goertzelMagSq(buf, SAMPLES_PER_BIT, F_T2_0);
  float pT2_1 = goertzelMagSq(buf, SAMPLES_PER_BIT, F_T2_1);

  float maxT1 = max(pT1_0, pT1_1);
  float maxT2 = max(pT2_0, pT2_1);
  if (outPeakPower) *outPeakPower = max(maxT1, maxT2);
  if (outIsTier1)   *outIsTier1   = (maxT1 >= maxT2);
  if (maxT1 >= maxT2) return (pT1_1 > pT1_0) ? 1 : 0;
  return (pT2_1 > pT2_0) ? 1 : 0;
}

bool waitForAcousticEnergy(uint32_t timeoutMs) {
  // Sample 5 ms bursts (220 samples) to lock onto the start of a chirp above noise
  const int probeN = 220;
  static int16_t probe[probeN];
  uint32_t periodUs = 1000000UL / SAMPLE_RATE_HZ;
  uint32_t startMs = millis();

  while (listenActive && (millis() - startMs < timeoutMs)) {
    uint32_t nextT = micros();
    for (int i = 0; i < probeN; i++) {
      while ((int32_t)(micros() - nextT) < 0) {}
      nextT += periodUs;
      probe[i] = (int16_t)analogRead(MIC_ADC_PIN) - 2048;
    }
    float e = max(
      max(goertzelMagSq(probe, probeN, F_T1_0), goertzelMagSq(probe, probeN, F_T1_1)),
      max(goertzelMagSq(probe, probeN, F_T2_0), goertzelMagSq(probe, probeN, F_T2_1))
    );
    if (e > 5.0e6f) return true; // Signal above ambient noise floor
  }
  return false;
}

void audioDspTask(void* param) {
  while (true) {
    if (!listenActive || packetReady) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }

    if (!waitForAcousticEnergy(4000)) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }

    uint32_t decodeStartMs = millis();
    // Wait for 1010 preamble + 0xAA sync byte via sliding shift register
    uint16_t shiftReg = 0;
    uint32_t startMs = millis();
    bool synced = false;
    bool tier1Detected = true;
    while (listenActive && (millis() - startMs < 2500)) {
      float peak = 0;
      bool isT1 = true;
      int bit = readBitFromAudioWindow(&peak, &isT1);
      tier1Detected = isT1;
      shiftReg = ((shiftReg << 1) | bit) & 0x0FFF;
      if (shiftReg == 0xAAA) { // 4-bit preamble 1010 + 0xAA
        synced = true;
        break;
      }
    }

    if (!synced) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }

    decodedPacket[0] = 0xAA;
    for (int byteIdx = 1; byteIdx < 7; byteIdx++) {
      uint8_t val = 0;
      for (int b = 0; b < 8; b++) {
        val = (val << 1) | readBitFromAudioWindow();
      }
      decodedPacket[byteIdx] = val;
    }

    uint8_t calcCrc = computeCRC8(&decodedPacket[1], 5);
    lastDecodeMs = millis() - decodeStartMs;
    strcpy(lastBandUsed, tier1Detected ? "T1_18.5k" : "T2_3.2k");

    if (calcCrc == decodedPacket[6]) {
      packetReady = true;
      listenActive = false;
    } else {
      Serial.printf("EVIDENCE_CSV,%lu,0,%s,%lu,0,CRC_FAIL\n",
                    (unsigned long)seqMerchant, lastBandUsed, (unsigned long)lastDecodeMs);
    }
  }
}

// ===================== MERKLE & NVS ===========================
// Compact FIPS 180-4 SHA-256 (works across ESP32 Arduino Core 2.x, 3.x, 4.x)
static inline uint32_t rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

void sha256Hex(const String& input, char* outHex65) {
  static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
  };
  uint32_t state[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  size_t len = input.length();
  size_t paddedLen = ((len + 9 + 63) / 64) * 64;
  uint8_t* msg = (uint8_t*)calloc(paddedLen, 1);
  memcpy(msg, input.c_str(), len);
  msg[len] = 0x80;
  uint64_t bitLen = (uint64_t)len * 8ULL;
  for (int i = 0; i < 8; i++) msg[paddedLen - 1 - i] = (uint8_t)(bitLen >> (i * 8));

  for (size_t off = 0; off < paddedLen; off += 64) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
      w[i] = ((uint32_t)msg[off+i*4]<<24) | ((uint32_t)msg[off+i*4+1]<<16) | ((uint32_t)msg[off+i*4+2]<<8) | msg[off+i*4+3];
    }
    for (int i = 16; i < 64; i++) {
      uint32_t s0 = rotr32(w[i-15],7) ^ rotr32(w[i-15],18) ^ (w[i-15]>>3);
      uint32_t s1 = rotr32(w[i-2],17) ^ rotr32(w[i-2],19)  ^ (w[i-2]>>10);
      w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=state[0],b=state[1],c=state[2],d=state[3],e=state[4],f=state[5],g=state[6],h=state[7];
    for (int i = 0; i < 64; i++) {
      uint32_t S1 = rotr32(e,6) ^ rotr32(e,11) ^ rotr32(e,25);
      uint32_t ch = (e & f) ^ ((~e) & g);
      uint32_t t1 = h + S1 + ch + K[i] + w[i];
      uint32_t S0 = rotr32(a,2) ^ rotr32(a,13) ^ rotr32(a,22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t t2 = S0 + maj;
      h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    state[0]+=a; state[1]+=b; state[2]+=c; state[3]+=d; state[4]+=e; state[5]+=f; state[6]+=g; state[7]+=h;
  }
  free(msg);
  for (int i = 0; i < 8; i++) sprintf(&outHex65[i * 8], "%08x", state[i]);
  outHex65[64] = '\0';
}

String computeBatchMerkleRoot() {
  if (batchCount == 0) {
    char emptyHash[65];
    sha256Hex("EMPTY", emptyHash);
    return String(emptyHash);
  }
  String level[MAX_BATCH_RECEIPTS];
  for (int i = 0; i < batchCount; i++) {
    OfflineReceipt& r = batchReceipts[i];
    String canonical = String(r.seqMerchant) + "|" + String(r.payerId) + "|" +
                       String(r.seqPayer) + "|" + String(r.amount) + "|" +
                       String(r.authType) + "|" + String(r.challenge);
    char h[65];
    sha256Hex(canonical, h);
    level[i] = String(h);
  }
  int n = batchCount;
  while (n > 1) {
    if (n % 2 == 1) { level[n] = level[n - 1]; n++; }
    for (int i = 0; i < n / 2; i++) {
      char h[65];
      sha256Hex(level[2 * i] + level[2 * i + 1], h);
      level[i] = String(h);
    }
    n /= 2;
  }
  return level[0];
}

void saveStateNVS() {
  nvs.begin("dhvanipay", false);
  nvs.putUInt("seqMerch", seqMerchant);
  nvs.putUInt("bal", merchantBalance);
  nvs.putUChar("bCount", batchCount);
  if (batchCount > 0) {
    nvs.putBytes("batch", batchReceipts, batchCount * sizeof(OfflineReceipt));
  }
  nvs.putUChar("sIdx", spentRingIdx);
  nvs.putBytes("spent", spentSeqRing, sizeof(spentSeqRing));
  nvs.end();
}

void loadStateNVS() {
  nvs.begin("dhvanipay", true);
  seqMerchant     = nvs.getUInt("seqMerch", 0);
  merchantBalance = nvs.getUInt("bal", 0);
  batchCount      = nvs.getUChar("bCount", 0);
  if (batchCount > MAX_BATCH_RECEIPTS) batchCount = 0;
  if (batchCount > 0) {
    nvs.getBytes("batch", batchReceipts, batchCount * sizeof(OfflineReceipt));
  }
  spentRingIdx    = nvs.getUChar("sIdx", 0) % SPENT_RING_SIZE;
  if (nvs.isKey("spent")) {
    nvs.getBytes("spent", spentSeqRing, sizeof(spentSeqRing));
  }
  nvs.end();
}

void enrollFingerprint() {
#if MOCK_SIM_MODE
  lcdShow("Enroll Mock OK", "ID #12 Ready");
  feedbackSuccess();
  return;
#else
  finger.getTemplateCount();
  uint16_t id = finger.templateCount + 1;
  if (id > 999) id = 1;
  char l0[17];
  snprintf(l0, sizeof(l0), "Enroll ID #%u", id);
  lcdShow(l0, "Place Thumb...");

  uint32_t t0 = millis();
  while (finger.getImage() != FINGERPRINT_OK) {
    if (millis() - t0 > 12000 || keypad.getKey() == 'C') { lcdShow("Enroll Timeout", ""); delay(1000); return; }
    delay(40);
  }
  if (finger.image2Tz(1) != FINGERPRINT_OK) { lcdShow("Scan 1 Failed", ""); feedbackError(); return; }

  lcdShow("Remove Thumb...", "");
  delay(1500);
  lcdShow(l0, "Place Again...");
  t0 = millis();
  while (finger.getImage() != FINGERPRINT_OK) {
    if (millis() - t0 > 12000) { lcdShow("Enroll Timeout", ""); delay(1000); return; }
    delay(40);
  }
  if (finger.image2Tz(2) != FINGERPRINT_OK || finger.createModel() != FINGERPRINT_OK || finger.storeModel(id) != FINGERPRINT_OK) {
    lcdShow("Enroll Failed!", "Try Again");
    feedbackError();
    return;
  }
  snprintf(l0, sizeof(l0), "Saved ID #%u!", id);
  lcdShow(l0, "Ready to Pay");
  feedbackSuccess();
#endif
}

// ===================== BIOMETRIC / PIN AUTH ===================
bool authenticateCustomer(char* outPayerId, char* outAuthType) {
  lcdShow("Scan Thumb OR", "# for 4-Pin Auth");
  uint32_t startMs = millis();

  while (millis() - startMs < 15000) {
    char k = keypad.getKey();
    if (k == 'C') return false;
    if (k == '#') {
      // Walk-in 4-digit offline PIN mode
      lcdShow("Enter 4-Dig PIN:", "");
      String pin = "";
      while (pin.length() < 4) {
        char pk = keypad.getKey();
        if (pk >= '0' && pk <= '9') {
          pin += pk;
          lcd.setCursor(pin.length() - 1, 1);
          lcd.print('*');
        } else if (pk == 'C') {
          return false;
        }
      }
      if (pin == WALKIN_PIN) {
        strcpy(outPayerId, "PIN_WALKIN");
        strcpy(outAuthType, "PIN");
        return true;
      }
      lcdShow("Invalid PIN!", "");
      feedbackError();
      return false;
    }

#if MOCK_SIM_MODE
    if (k == 'A') {
      strcpy(outPayerId, "BIO_FINGER_12");
      strcpy(outAuthType, "R307");
      return true;
    }
#else
    if (finger.getImage() == FINGERPRINT_OK) {
      if (finger.image2Tz() == FINGERPRINT_OK && finger.fingerSearch() == FINGERPRINT_OK) {
        snprintf(outPayerId, 20, "BIO_FINGER_%02d", finger.fingerID);
        strcpy(outAuthType, "R307");
        return true;
      } else {
        lcdShow("Thumb Mismatch!", "Try Again...");
        feedbackError();
      }
    }
#endif
    delay(30);
  }
  return false;
}

// ===================== WIFI MERKLE SYNC =======================
void performBatchSync() {
  if (batchCount == 0) {
    lcdShow("Nothing to Sync", "0 Offline Sales");
    delay(1500);
    return;
  }
  lcdShow("Connecting WiFi", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) delay(250);

  if (WiFi.status() != WL_CONNECTED) {
    lcdShow("WiFi Failed!", "Still Safe Offline");
    feedbackError();
    return;
  }

  String root = computeBatchMerkleRoot();
  String json = "{\"merchant_id\":\"" + String(MERCHANT_ID) + "\",\"merkle_root\":\"" + root + "\",\"receipts\":[";
  for (int i = 0; i < batchCount; i++) {
    OfflineReceipt& r = batchReceipts[i];
    if (i > 0) json += ",";
    json += "{\"seq_merchant\":" + String(r.seqMerchant) +
            ",\"payer_id\":\"" + String(r.payerId) +
            "\",\"seq_payer\":" + String(r.seqPayer) +
            ",\"amount\":" + String(r.amount) +
            ",\"auth_type\":\"" + String(r.authType) +
            "\",\"challenge\":\"" + String(r.challenge) + "\"}";
  }
  json += "]}";

  HTTPClient http;
  http.begin(SYNC_SERVER);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(json);
  http.end();
  WiFi.disconnect(true);

  if (code == 200) {
    batchCount = 0;
    saveStateNVS();
    lcdShow("BANK SYNC OK!", "Ledger Settled");
    feedbackSuccess();
  } else {
    lcdShow("Sync Error!", "Retry Later");
    feedbackError();
  }
}

// ===================== SETUP & LOOP ===========================
void setup() {
  Serial.begin(115200);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(MIC_ADC_PIN, INPUT);
  analogReadResolution(12);

  lcd.init();
  lcd.backlight();
  lcdShow("DhvaniPay Ready", "Booting NVS...");
  loadStateNVS();

#if !MOCK_SIM_MODE
  fpSerial.begin(57600, SERIAL_8N1, R307_RX_PIN, R307_TX_PIN);
  finger.begin(57600);
#endif

  // Launch real-time audio DSP task pinned to Core 1
  xTaskCreatePinnedToCore(audioDspTask, "AudioDSP", 8192, NULL, 2, NULL, 1);

  char line1[17];
  snprintf(line1, sizeof(line1), "Bal: Rs.%lu", (unsigned long)merchantBalance);
  lcdShow("DhvaniPay READY", line1);
}

void loop() {
  static String amtStr = "";
  char k = keypad.getKey();
  if (!k) return;

  if (k >= '0' && k <= '9' && amtStr.length() < 3) {
    amtStr += k;
    char l1[17];
    snprintf(l1, sizeof(l1), "Amt: Rs.%s", amtStr.c_str());
    lcdShow("Enter Amount (*)", l1);
  } else if (k == 'C') {
    amtStr = "";
    char l1[17];
    snprintf(l1, sizeof(l1), "Bal: Rs.%lu", (unsigned long)merchantBalance);
    lcdShow("DhvaniPay READY", l1);
  } else if (k == '#' && amtStr.length() == 0) {
    performBatchSync();
    char l1[17];
    snprintf(l1, sizeof(l1), "Bal: Rs.%lu", (unsigned long)merchantBalance);
    lcdShow("DhvaniPay READY", l1);
  } else if (k == 'D' && amtStr.length() == 0) {
    enrollFingerprint();
    char l1[17];
    snprintf(l1, sizeof(l1), "Bal: Rs.%lu", (unsigned long)merchantBalance);
    lcdShow("DhvaniPay READY", l1);
  } else if (k == '*' && amtStr.length() > 0) {
    uint16_t amt = (uint16_t)amtStr.toInt();
    amtStr = "";
    if (amt < 1 || amt > 200) {
      lcdShow("Cap Exceeded!", "Max Rs.200/tx");
      feedbackError();
      return;
    }

    // Generate fresh 16-bit R_merchant challenge
    uint16_t rMerch = (uint16_t)(esp_random() & 0xFFFF);
    char chalHex[5];
    snprintf(chalHex, sizeof(chalHex), "%04X", rMerch);

    char payerId[20], authType[6];
    if (!authenticateCustomer(payerId, authType)) {
      lcdShow("Auth Cancelled", "");
      delay(1000);
      return;
    }

    char l0[17], l1[17];
    snprintf(l0, sizeof(l0), "Code:%s Rs.%u", chalHex, amt);
    lcdShow(l0, "Play Chirp Now..");

    packetReady = false;
    listenActive = true;
    uint32_t waitStart = millis();

    while (!packetReady && (millis() - waitStart < 6000)) {
#if MOCK_SIM_MODE
      if (Serial.available() >= 7) {
        for (int i = 0; i < 7; i++) decodedPacket[i] = Serial.read();
        packetReady = true;
        listenActive = false;
      }
#endif
      delay(20);
    }
    listenActive = false;

    if (!packetReady) {
      Serial.printf("EVIDENCE_CSV,%lu,%u,NONE,6000,0,TIMEOUT\n",
                    (unsigned long)seqMerchant, amt);
      lcdShow("Timeout! No", "Chirp Detected");
      feedbackError();
      return;
    }

    uint16_t pktAmt  = decodedPacket[1];
    uint16_t pktSeq  = ((uint16_t)decodedPacket[2] << 8) | decodedPacket[3];
    uint16_t pktChal = ((uint16_t)decodedPacket[4] << 8) | decodedPacket[5];

    if (pktChal != rMerch || pktAmt != amt || isSeqAlreadySpent(pktSeq)) {
      Serial.printf("EVIDENCE_CSV,%lu,%u,%s,%lu,1,REPLAY_OR_MISMATCH\n",
                    (unsigned long)seqMerchant, amt, lastBandUsed, (unsigned long)lastDecodeMs);
      lcdShow("ERR: REPLAY /", "INVALID TOKEN!");
      feedbackError();
      return;
    }

    // Commit to NVS odometer & batch ledger
    recordSpentSeq(pktSeq);
    seqMerchant++;
    merchantBalance += amt;

    if (batchCount < MAX_BATCH_RECEIPTS) {
      OfflineReceipt& r = batchReceipts[batchCount++];
      r.seqMerchant = seqMerchant;
      strncpy(r.payerId, payerId, sizeof(r.payerId));
      r.seqPayer = pktSeq;
      r.amount = amt;
      strncpy(r.authType, authType, sizeof(r.authType));
      strncpy(r.challenge, chalHex, sizeof(r.challenge));
    }
    saveStateNVS();

    Serial.printf("EVIDENCE_CSV,%lu,%u,%s,%lu,1,SUCCESS\n",
                  (unsigned long)seqMerchant, amt, lastBandUsed, (unsigned long)lastDecodeMs);

    snprintf(l0, sizeof(l0), "Rs.%u RECEIVED!", amt);
    snprintf(l1, sizeof(l1), "OFFLINE OK #%lu", (unsigned long)seqMerchant);
    lcdShow(l0, l1);
    feedbackSuccess();
  }
}
