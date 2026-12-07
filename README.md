# DhvaniPay: Offline Acoustic & Biometric CBDC (e₹) Micro-POS
### Zero-Internet Digital Rupee Payment Terminal for Feature Phones & Rural Commerce

[![Hackathon](https://img.shields.io/badge/SciX%20India%20Hackathon-Stage%202%20Prototype-blue.svg)](https://scix.in)
[![Category](https://img.shields.io/badge/Category-Engineering%20%7C%20Smart%20Systems-orange.svg)]()
[![Hardware BOM](https://img.shields.io/badge/Prototype%20BOM-%E2%82%B91%2C929-green.svg)]()
[![Audio Protocol](https://img.shields.io/badge/Audio-Dual--Band%2018--20kHz%20%2B%203.5kHz-red.svg)]()
[![Security](https://img.shields.io/badge/Anti--Fraud-3--Layer%20Hardware%20Odometer-purple.svg)]()

---

## 1. Overview
**DhvaniPay** is a ₹1,929 standalone physical Point-of-Sale (Micro-POS) terminal engineered to execute **100% offline Digital Rupee (e₹) transactions** in ~1.2 seconds using acoustic waves and local biometric authentication—requiring **zero cellular data, zero Wi-Fi, and zero Bluetooth**.

Over 25 crore Indians rely on ₹1,000 keypad feature phones lacking cameras for QR codes and NFC chips for tap-to-pay, while rural weekly *mandis* experience 30–40% UPI failure rates due to cellular tower congestion. Because every phone has a speaker and microphone, DhvaniPay turns standard audio hardware into a universal, tamper-proof payment channel.

---

## 2. Fail-Proof 3-Tier Architecture
* **Tier 1 (Smartphones in Airplane Mode):** Silent `18.5 / 19.5 kHz` near-ultrasound BFSK + CRC-8 audio transfer.
* **Tier 2 (₹1,000 Keypad Phones):** `3.2 / 4.0 kHz` voice-band fallback engineered for 8 kHz telephony speakers/DACs via SIM Toolkit / SMS-cached tokens.
* **Tier 3 (Walk-In / Dead Battery):** Local R307 fingerprint (`<1s` match) + 4-digit offline PIN on the 4×4 keypad.

### 3-Layer Offline Anti-Fraud
1. **Ephemeral Challenge (`R_merchant`):** Fresh single-use nonce per sale defeats audio replay attacks.
2. **Risk-Bounded Offline Cap:** Aligned with RBI offline e₹ norms (**₹200/tx**, **₹2,000 max offline cap**) + payer-side sequence counter.
3. **Biometric Accountability & Torn-Write-Proof NVS Odometer:** Every receipt binds the R307 biometric hash (or PIN) and locks inside ESP32 wear-leveled NVS ping-pong flash banks (`>1,000,000` cycles, CRC-32 atomic commits) until `<2 KB` Merkle batch sync.

---

## 3. Repository Structure & Team Trackers

> **Live Team Tracker:** See [`PROJECT_STATUS.md`](PROJECT_STATUS.md) for task assignments, weekly sprint progress, and known issues.

```text
Scix_Hackathon/
├── PROJECT_STATUS.md                         # Live 4-member task board, sprint checklist & issues log
├── docs/
│   ├── README.md                             # Documentation index & status
│   ├── PROTOTYPE_ARCHITECTURE_AND_SPECS.md   # System pipeline, 7-byte BFSK frame, BOM & demo script
│   ├── STAGE2_HARDWARE_AND_BUILD_GUIDE.md    # Shopping list, conflict-free ESP32 GPIO map & 30% Evidence plan
│   ├── SYSTEM_DEFENSE_AND_EDGE_CASES.md      # Technical Q&A & failure-mode engineering defense
│   └── SciX India Hackathon.pdf              # Official Stage 2 rules & evaluation handbook
├── src/
│   ├── audio_dsp/                            # Offline phone sender & acoustic test tools (see README)
│   ├── firmware/                             # ESP32 receiver firmware (see README)
│   └── sync_server/                          # Local Merkle batch sync bank dashboard (see README)
├── .gitignore
└── README.md                                 # DhvaniPay Stage 2 Prototype homepage
```

---

## 4. Prototype Hardware BOM (₹1,929 Total)

| Component | Role in Prototype | Cost (₹) |
|---|---|---|
| **ESP32 38-Pin Dev Board** | 240 MHz dual-core CPU, Goertzel DSP, NVS odometer & Wi-Fi sync | ₹499 |
| **R307 Optical Fingerprint Module** | Local biometric template matching (`<1s`, 500 DPI, UART) | ₹719 |
| **16×2 LCD Display + I2C** | Offline balance, challenge & settlement confirmation | ₹212 |
| **MAX9814 AGC Mic + Speaker/Amp** | Dual-band acoustic front-end wired to ADC1 (`GPIO 34`) | ₹319 |
| **4×4 Keypad, LEDs, Buzzer & Cradle** | Amount/PIN input, audio-visual status & 5–8 cm acoustic dock | ₹180 |
| **Total Prototype Hardware Cost** | **Complete Standalone Micro-POS** | **₹1,929** |

---

## 5. Team DEADCODE (VNIT Nagpur) — Work Split
* **Raj Patil (Software):** ESP32 Core 1 Goertzel DSP, `CRC-8` framing, `R_merchant` anti-replay & NVS atomic ledger
* **Laksh Kachure (Software):** ESP32 Core 0 UI/R307/Wi-Fi sync, `bank_sync_server.py` dashboard & Stage 2 Evidence PDF
* **Nakul Yawalkar (Hardware):** BOM procurement, main ESP32 wiring (R307, LCD, Keypad, LEDs), Replay & Power-Cut tests
* **Soumik Das (Hardware):** MAX9814 calibration, 5–8 cm acoustic cradle enclosure, Distance/Noise benchmarks & demo video
