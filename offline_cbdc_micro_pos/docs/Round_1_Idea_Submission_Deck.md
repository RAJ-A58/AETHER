# DhvaniPay: Offline Acoustic & Biometric CBDC (e₹) Micro-POS
## SciX India Hackathon — Stage 1: Idea Pitch Deck (8 Slides, Fail-Proof v2)

**Track:** SciX India Hackathon (Organized by SciAstra Labs · Innovation Partner: CiiA)  
**Category:** Engineering (Smart Systems, Devices, Electronics)  
**Target Grand Finale:** CiiA-6 National Science Exhibition, Nehru Science Centre, Worli, Mumbai (4–6 Feb 2027)  
**Hardware Budget (Prototype BOM):** ₹1,929  
**Team:** DEADCODE (VNIT Nagpur) — Raj Patil, Nakul Yawalkar, Soumik Das, Laksh Kachure  

---

### Slide 1: Title & Hook
* **Main Title:** DhvaniPay: Offline Acoustic & Biometric CBDC (e₹) Micro-POS
* **Subtitle:** Zero-Internet Digital Rupee Payment & Biometric Authentication Terminal for 25 Crore Feature Phones
* **Key Metrics at a Glance:**
  * `₹1,929 Total BOM` | `Dual-Band Audio (18–20 kHz + 3.5 kHz)` | `3-Layer Anti-Double-Spend` | `25 Crore Feature Phones`

---

### Slide 2: Relevance (20%) — The Offline Payment Void & Feature Phone Exclusion
* **The 25-Crore Hardware Void:** Over 25 crore Indians rely on ₹1,000 keypad feature phones (JioBharat, Nokia 105) with no camera for QR codes and no NFC chips.
* **Rural Tower Drop & Double-Spend Fraud:** Cellular congestion in weekly village *mandis* causes 30–40% of UPI payments to fail, while offline cash tokens risk replay or multi-shop double-spending without a central server.

---

### Slide 3: Novelty (25%) — Current Alternatives Fail at the Rural Edge
* **UPI QR Codes:** Requires 4G data + camera; 0% usable on basic keypad phones.
* **Cloud Soundboxes:** Voice alert only; requires 4G SIM + ₹125/month merchant rental.
* **Contactless NFC & SIM-SE Pilots:** Commercial POS costs ₹8,000–₹12,000; SIM upgrades cost ₹500+ and require telecom cooperation.
* **DhvaniPay Advantage:** ₹1,929 universal audio-and-biometric terminal with zero customer hardware upgrades.

---

### Slide 4: Proposed Solution — Fail-Proof 3-Tier Offline Architecture
* **Pipeline:** `INPUT (4×4 Keypad)` ➔ `AUTH (R307 Biometric / 4-Digit PIN)` ➔ `CHIRP (Acoustic Cradle)` ➔ `SETTLE (NVS Odometer + LCD)`
* **3-Tier Compatibility:**
  1. **Tier 1 (Smartphones in Airplane Mode):** 18–20 kHz silent near-ultrasound BFSK chirp.
  2. **Tier 2 (₹1,000 Keypad Phones):** 3.2–4.0 kHz voice-band fallback engineered for cheap 8 kHz telephony DACs via SIM Toolkit / SMS-cached tokens.
  3. **Tier 3 (Walk-In / Dead Battery Fallback):** 4-digit offline PIN + R307 thumbprint handles visiting customers beyond the 1,000-template limit or dead phone batteries.

---

### Slide 5: Feasibility (25%) — Noise-Immune DSP & Flash-Safe Odometer
* **Adaptive Acoustic DSP & Error Correction:**
  * Top-mounted **5–8 cm acoustic cradle** + **MAX9814 AGC** normalizes volume and shields crowd noise.
  * **Goertzel filter (<15 ms)** + **Hamming/CRC-8 forward error correction** auto-fixes bit flips in noisy *mandis*.
* **Torn-Write-Proof NVS Odometer:**
  * Uses **ESP32 NVS wear-leveling** across 4 KB flash sectors (>1,000,000 lifetime sales).
  * **Atomic ping-pong commits with CRC-32** prevent balance/counter corruption if battery disconnects mid-sale.

---

### Slide 6: Novelty (25%) — 3-Layer Cross-Merchant Double-Spend Defense
1. **Layer 1 — Ephemeral Challenge Lock (`R_merchant`):** Fresh 8-byte random challenge per sale defeats audio replay attacks.
2. **Layer 2 — Risk-Bounded Offline Cap:** Aligned with RBI offline e₹ norms, enforces a ₹200 per-tx limit and ₹2,000 total offline cap with a payer-side sequence counter.
3. **Layer 3 — Biometric Accountability:** Every offline receipt binds the customer's R307 biometric hash (or verified PIN). During daily <2 KB Merkle batch sync, any cross-merchant double-spend is 100% traceable, triggering instant bank clawback and wallet freeze.

---

### Slide 7: Feasibility (25%) — Frugal Hardware: ₹1,929 BOM & 4-Week Milestone Plan
* **BOM (₹1,929 Total):** ESP32 (₹499) + R307 Fingerprint (₹719) + 16×2 I2C LCD (₹212) + MAX9814 Mic & Speaker (₹319) + 4×4 Keypad & Acoustic Cradle Case (₹180).
* **4-Week Sprint:** Week 1–2 Dual-band acoustic dock + R307 UART; Week 3–4 NVS atomic counter, CRC/replay stress tests, Merkle sync mock & Airplane Mode live demo.

---

### Slide 8: Impact (20%) — National Impact Alignment & 4-Phase Live Demonstration
* **National Alignment:** Supports RBI's offline Digital Rupee (e₹) mandate, empowers 25 crore feature phone users, and saves 1.5 crore Kirana stores ₹125/month in Soundbox rentals.
* **CiiA-6 Live Demo:**
  * **Phase 1:** Evaluator puts phone in Airplane Mode on the acoustic cradle.
  * **Phase 2:** Merchant types ₹50; evaluator scans thumb on R307 (or enters walk-in PIN).
  * **Phase 3:** Phone plays 1.2s dual-band chirp decoded cleanly via Goertzel + CRC-8.
  * **Phase 4:** LCD flashes `"₹50 RECEIVED · OFFLINE SUCCESS"`; replaying the recorded audio fails instantly.
