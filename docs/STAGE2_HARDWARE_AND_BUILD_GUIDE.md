# DhvaniPay — Stage 2 Hardware, Wiring & Build Guide
**Deadline:** 5 January 2027 | **Deliverables:** 6–10 Slide PDF + 3–5 Min Unlisted Video

---

## 1. Exact Shopping List (Order Immediately)

| # | Component | Purpose | Qty | Est. Cost (₹) |
|---|---|---|---|---|
| 1 | **ESP32 38-Pin Dev Board (CP2102)** | Main MCU (Goertzel DSP + NVS atomic counter + Wi-Fi batch sync) | 1 | ₹499 |
| 2 | **R307 Optical Fingerprint Sensor** | Local biometric match (<1s, UART 57,600 baud) | 1 | ₹719 |
| 3 | **16×2 LCD with I2C Backpack (PCF8574)** | Offline balance & status display | 1 | ₹212 |
| 4 | **MAX9814 Electret Mic AGC Amplifier** | High-frequency audio capture (40/50/60 dB AGC) | 1 | ₹220 |
| 5 | **PAM8403 Amp + 8Ω Mini Speaker (or Active Piezo Buzzer)** | Audio challenge / payment confirmation beeps | 1 | ₹99 |
| 6 | **4×4 Matrix Membrane Keypad** | Merchant amount entry + walk-in 4-digit PIN | 1 | ₹75 |
| 7 | **Breadboard + M-M / M-F Jumper Wires + 2 LEDs (Red/Green) + 220Ω Resistors** | Prototyping & instant visual status feedback | 1 set | ₹105 |
| **Total** | **Complete Working Prototype** | — | — | **₹1,929** |

> **Power Tip:** Power the ESP32 via USB-C/Micro-USB from any standard mobile power bank during the demo (no extra battery charger board needed for Stage 2).

---

## 2. Conflict-Free ESP32 38-Pin GPIO Wiring Map

> **Critical Rule:** On ESP32, **ADC2 pins cannot be used while Wi-Fi is active** (needed for Merkle batch sync). Therefore, the **MAX9814 microphone MUST be wired to ADC1 (`GPIO 34`)**. Avoid strapping pins (`GPIO 0, 2, 12, 15`) for keypad/LCD.

| Module | Module Pin | ESP32 Pin | Notes |
|---|---|---|---|
| **MAX9814 Mic** | `VCC` | `3V3` | Use clean 3.3V rail (not 5V) to match ESP32 ADC max |
| | `GND` | `GND` | Common ground |
| | `OUT` | **`GPIO 34`** | **ADC1_CH6** (input-only, Wi-Fi safe) |
| | `GAIN` | `GND` or Floating | Floating = 60 dB gain (best for 10–30 cm), `VCC` = 40 dB |
| **R307 Fingerprint** | `VCC` (Red) | `5V / VIN` | R307 optical LED needs 5V for reliable scan |
| | `GND` (Black) | `GND` | Common ground |
| | `TX` (Yellow) | **`GPIO 16`** (`RX2`) | Hardware Serial2 RX (57,600 baud) |
| | `RX` (Green) | **`GPIO 17`** (`TX2`) | Hardware Serial2 TX |
| **16×2 I2C LCD** | `VCC` | `5V / VIN` | Contrast is crispest at 5V |
| | `GND` | `GND` | Common ground |
| | `SDA` | **`GPIO 21`** | Default ESP32 I2C SDA |
| | `SCL` | **`GPIO 22`** | Default ESP32 I2C SCL |
| **4×4 Keypad** | `R1, R2, R3, R4` | **`GPIO 13, 14, 27, 26`** | Safe digital GPIOs |
| | `C1, C2, C3, C4` | **`GPIO 18, 33, 32, 4`** | Safe digital GPIOs |
| **Buzzer & LEDs** | Active Buzzer `+` | **`GPIO 25`** | Confirmation / error beeps |
| | Green LED (`+` via 220Ω) | **`GPIO 19`** | Payment Approved |
| | Red LED (`+` via 220Ω) | **`GPIO 23`** | Replay / Error Rejected |

---

## 3. Stage 2 Evidence Plan (30% of Total Score)

Judges grade Stage 2 heavily on **real measured proof**. Capture these 4 datasets as soon as your hardware is wired:

1. **Distance vs. Decode Success Rate:** 20 packets each at `5 cm` (cradle), `15 cm`, and `30 cm` — log `% Success` and `CRC-8 Corrections`.
2. **Quiet vs. 75 dB Mandi Noise Stress Test:** Play YouTube crowded-market audio next to the terminal and record `% Success` for both `18.5/19.5 kHz` (Tier 1) and `3.2/4.0 kHz` (Tier 2).
3. **Replay Attack Rejection Test:** Record a valid chirp on a second phone, play it back 10 times, and log `10/10 Rejected` (`ERR: REPLAY / SEQ USED`).
4. **Power-Cut / Torn-Write Test:** Unplug USB mid-transaction 5 times and verify NVS atomic ping-pong bank preserves exact previous balance & sequence number.
