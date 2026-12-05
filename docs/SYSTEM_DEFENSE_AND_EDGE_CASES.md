# DhvaniPay: System Defense Dossier & Edge-Case Engineering
## Technical Defense Guide for Evaluator Q&A and Viva (CiiA-6 & SciX)

---

### Question 1: A ₹1,000 keypad feature phone (like Nokia 105) cannot install apps and its speaker cuts off above 8–12 kHz. How does it transmit 18–20 kHz encrypted audio?
* **The Drawback We Identified:** Basic RTOS keypad phones lack app stores and have narrow-band telephony speakers/DACs (typically rolling off above 8–12 kHz).
* **Our Fail-Proof 3-Tier Fix:**
  1. **Tier 1 — Smartphones & KaiOS (JioPhone/JioBharat) in Airplane Mode:** Uses silent **18–20 kHz near-ultrasound BFSK** chirps via offline wallet app.
  2. **Tier 2 — Basic ₹1,000 Keypad Phones (Voice-Band Fallback):** DhvaniPay's Goertzel decoder automatically listens on a **3.2–4.0 kHz audible-safe FSK fallback band** (guaranteed to pass through 100% of cheap telephony speakers) triggered via **SIM Toolkit (STK) / pre-cached SMS token**.
  3. **Tier 3 — Phone-Free / Dead-Battery Mode:** Customer enters their phone number + 4-digit offline PIN on the 4×4 keypad and scans their thumbprint on the R307 sensor against their pre-funded village wallet quota.

---

### Question 2: The monotonic counter is on the merchant's ESP32. What stops a dishonest buyer from spending the same ₹500 at Merchant A and then walking to offline Merchant B?
* **The Drawback We Identified:** A merchant-side counter stops replay attacks at *one* merchant, but two disconnected merchants cannot see each other's ledgers in real time.
* **Our Fail-Proof RBI-Aligned Fix (3-Layer Double-Spend Containment):**
  1. **Risk-Bounded Offline Cap:** Just like RBI's official offline e₹ rules and EMV/Metro cards, offline wallets carry a strict **per-transaction limit (₹200)** and **cumulative offline cap (₹2,000)** stored under a payer-side sequence counter.
  2. **Biometric Identity Binding:** Every offline transaction requires the customer's **R307 thumbprint** (or verified phone+PIN), binding a non-repudiable biometric hash to the signed receipt.
  3. **End-of-Day Clawback & Blacklist:** During Merkle batch sync, any cross-merchant double-spend is **100% traceable to the verified identity**, triggering automatic bank debit/clawback and instant offline wallet suspension.
  4. **Merchant-Side Hardware Counter:** Guarantees the *merchant* cannot duplicate or tamper with stored receipts before settlement.

---

### Question 3: What if the shopkeeper is in a loud vegetable mandi with horns honking and vendors shouting, or the phone is held at a bad angle?
* **Defense:**
  1. **Acoustic Frequency Separation:** Market noise and human speech sit below 4–8 kHz. The 18–20 kHz band has near-zero ambient noise.
  2. **MAX9814 Auto-Gain Pre-Amp + Goertzel Filter:** Hardware AGC compresses loud ambient spikes while the narrow-band Goertzel filter (±50 Hz) isolates only the exact carrier tones.
  3. **Physical Acoustic Cradle:** The ₹180 enclosure includes a top-mounted alignment cradle (~5–8 cm fixed distance) that guides phone placement and shields wind/crowd noise.
  4. **CRC-8 + Hamming Error Correction:** Single-bit acoustic glitches are automatically corrected in firmware without failing the payment.

---

### Question 4: Doesn't writing a monotonic counter to ESP32 flash on every sale wear out the flash or corrupt data if power fails mid-write?
* **Defense:**
  1. **Wear-Leveled NVS + Atomic Ping-Pong Banks:** Instead of overwriting one flash address, firmware uses ESP32 Non-Volatile Storage (NVS) wear-leveling across multiple 4 KB sectors (extending life to **>1,000,000 transactions**).
  2. **Torn-Write Immunity:** Each state update writes to an alternating bank with a **CRC-32 checksum** before committing, so a sudden battery disconnect mid-transaction never corrupts balances or counters.

---

### Question 5: The R307 sensor only holds 1,000 fingerprints. What if a visiting customer from another village isn't enrolled on this shopkeeper's device?
* **Defense:**
  1. **Regular Customers (90% of rural Kirana trade):** Pre-enrolled in the terminal's 1,000-slot local R307 flash memory (sufficient for an entire village/ward) for <1s tap-and-pay.
  2. **Walk-In / Visiting Customers:** Use **4×4 Keypad Offline PIN + Phone Audio Token** mode, requiring zero prior biometric enrollment on that specific merchant's box.

---

### Question 6: What stops an attacker from recording the payment sound and playing it again later (Replay Attack)?
* **Defense:**
  1. **Ephemeral Challenge (`R_merchant`):** The terminal generates a fresh single-use 8-byte random challenge per sale. The phone binds this challenge into the signed acoustic payload.
  2. **Monotonic Counter Lock:** Once sequence #142 is settled, the terminal locks it in NVS. Replaying an old recording fails both the challenge check and the sequence check, triggering **"REPLAY REJECTED"**.

---

### Question 7: How does the merchant convert offline tokens into real bank money, and what if the battery dies?
* **Defense:**
  1. **Batch Merkle Sync:** Compact 64-byte signed receipts are aggregated into a <2 KB Merkle proof and uploaded to the bank/RBI e₹ gateway whenever the merchant reaches Wi-Fi or cellular data (daily or weekly).
  2. **48+ Hour Battery Life:** ESP32 deep-sleep (<5 mA idle) on a standard 18650 Li-ion cell or any USB-C mobile power bank provides 48+ hours of off-grid runtime.
