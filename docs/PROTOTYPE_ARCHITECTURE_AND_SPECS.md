# DhvaniPay — Prototype Architecture & Technical Specifications
**Project:** Offline Dual-Band Acoustic & Biometric CBDC (e₹) Micro-POS  
**Track:** SciX India Hackathon — Stage 2 Prototype (6 Dec 2026 – 5 Jan 2027)  
**Target Exhibition:** CiiA-6 National Science Exhibition, Nehru Science Centre, Worli, Mumbai (4–6 Feb 2027)  
**Team DEADCODE (VNIT Nagpur):** Raj Patil, Nakul Yawalkar, Soumik Das, Laksh Kachure  

---

## 1. Core Problem & Target Constraints
* **Feature Phone Hardware Barrier:** Over 25 crore Indians use ₹1,000 keypad feature phones (JioBharat, Nokia 105) lacking cameras for QR codes and NFC chips for tap-to-pay.
* **Rural Network Blackouts:** In weekly village *mandis* and remote areas, cellular congestion causes 30–40% of online UPI transactions to fail.
* **Offline Double-Spend Risk:** Without a live bank server, an offline digital cash token must be protected against audio replay and multi-merchant double-spending.

---

## 2. Fail-Proof 3-Tier System Architecture

### End-to-End Transaction Pipeline (`1.2 seconds` target settlement)
```text
[1. Merchant Keypad (4x4)]  -->  Enters amount (₹1–₹200 offline cap) & generates 8-byte R_merchant challenge
          │
          ▼
[2. Identity Verification]  -->  Regulars: R307 Optical Fingerprint (<1s, 500 DPI, UART 57600)
                                 Walk-ins: 4-Digit Offline PIN via 4x4 Keypad
          │
          ▼
[3. Acoustic Cradle & Mic]  -->  Phone in 5–8 cm cradle plays BFSK + CRC-8 audio frame
                                 • Tier 1 (Smartphones): 18.5 / 19.5 kHz near-ultrasound
                                 • Tier 2 (Keypad Phones): 3.2 / 4.0 kHz voice-band fallback
                                 MAX9814 AGC mic (GPIO 34 / ADC1) captures audio
          │
          ▼
[4. ESP32 DSP & Settlement] -->  Goertzel filter (<15 ms) + CRC-8 error check
                                 Verifies R_merchant + Payer Seq + NVS Atomic Counter (+1)
                                 16x2 I2C LCD + Buzzer + Green/Red LED confirms result
          │
          ▼
[5. End-of-Day Batch Sync]  -->  Press '#' when Wi-Fi hotspot available
                                 Uploads <2 KB Merkle root proof to bank/RBI e₹ endpoint
```

---

## 3. Security & Anti-Fraud Protocol

| Layer | Mechanism | What It Defeats |
|---|---|---|
| **Layer 1: Ephemeral Challenge** | Terminal issues fresh `R_merchant` nonce per sale; phone binds it into the signed BFSK frame. | Audio recording / replay attacks across terminals or time. |
| **Layer 2: Risk-Bounded Offline Cap** | Aligned with RBI offline e₹ norms: **₹200 max per tx**, **₹2,000 cumulative offline cap**, with payer-side sequence counter (`seq_payer`). | Unlimited multi-shop offline exposure. |
| **Layer 3: Biometric Accountability** | Every receipt binds the R307 biometric hash (or verified PIN). Any cross-merchant double-spend is 100% traceable during Merkle batch sync for instant clawback & wallet freeze. | Anonymous offline double-spending across merchants. |
| **Layer 4: Torn-Write-Proof NVS Odometer** | ESP32 NVS wear-leveling across 4 KB flash sectors (>1,000,000 lifetime sales) using alternating ping-pong commits + CRC-32 checksums. | Flash wear-out, merchant ledger tampering, and mid-sale battery-cut corruption. |

---

## 4. Acoustic Frame Format (`7 Bytes = 56 Bits @ 20 ms/bit = 1.12 s`)
* **Preamble:** 4 bits (`1010`) for clock synchronization
* **Byte 0:** Sync header (`0xAA`)
* **Byte 1:** Payment amount (`₹1`–`₹200`)
* **Bytes 2–3:** Payer monotonic sequence (`seq_payer`, 16-bit big-endian)
* **Bytes 4–5:** Ephemeral merchant challenge (`R_merchant`, 16-bit for prototype / 64-bit in production)
* **Byte 6:** `CRC-8` (`poly = 0x07`) over Bytes 1–5 for noise immunity and error detection

---

## 5. Prototype Bill of Materials (₹1,929 Total)

| Component | Role | Qty | Cost (₹) |
|---|---|---|---|
| **ESP32 38-Pin Dev Board** | 240 MHz dual-core MCU, Goertzel DSP, NVS odometer, Wi-Fi sync | 1 | ₹499 |
| **R307 Optical Fingerprint Module** | Local biometric template matching (<1s, 1,000 templates, UART) | 1 | ₹719 |
| **16×2 LCD Display + I2C** | Offline balance, challenge, and settlement confirmation | 1 | ₹212 |
| **MAX9814 AGC Mic + Speaker/Amp** | Dual-band acoustic front-end (18–20 kHz + 3.2–4.0 kHz) | 1 | ₹319 |
| **4×4 Keypad, LEDs, Buzzer & Cradle** | Amount/PIN input, audio-visual status & 5–8 cm acoustic dock | 1 set | ₹180 |
| **Total Prototype Cost** | **Complete Standalone Micro-POS** | — | **₹1,929** |

---

## 6. Stage 2 Live Demo Script (3–5 Minute Video & CiiA-6)
1. **Hardware Walkthrough:** Close-up of ESP32, R307, MAX9814 mic dock, 16×2 LCD, 4×4 keypad, buzzer, and Red/Green LEDs.
2. **Airplane Mode Payment:** Place phone in Airplane Mode (zero 4G/Wi-Fi/Bluetooth) in the acoustic dock $\to$ enter `₹50` $\to$ scan thumbprint on R307 $\to$ play 1.12s chirp $\to$ LCD flashes `"₹50 RECEIVED · OFFLINE SUCCESS"` + Green LED + happy beep.
3. **Replay Attack Failure Test:** Play a recorded copy of the same chirp from a second phone $\to$ LCD flashes `"ERR: REPLAY REJECTED"` + Red LED + 3 error buzzes.
4. **End-of-Day Batch Sync:** Enable Wi-Fi hotspot $\to$ press `#` $\to$ terminal uploads `<2 KB` Merkle proof to local bank sync dashboard showing updated merchant balance.
