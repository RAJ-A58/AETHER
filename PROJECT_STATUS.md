# DhvaniPay — Live Project Status, Tasks & Issues Tracker
**Hackathon:** SciX India Hackathon — Stage 2 Prototype (6 Dec 2026 – 5 Jan 2027)  
**Team:** DEADCODE (VNIT Nagpur)

---

## 1. Team Ownership Matrix

| Member | Primary Ownership | Repo Folder |
|---|---|---|
| **Raj Patil** | ESP32 Dual-Core Firmware, Goertzel DSP & NVS Anti-Replay Security | `src/firmware/` |
| **Nakul Yawalkar** | Hardware Wiring (R307, MAX9814, LCD, Keypad) & Acoustic Bench Testing | `docs/`, Bench Hardware |
| **Soumik Das** | Acoustic Framing (`dhvanipay_phone_sender.html`), Merkle Sync Server & Evidence Logs | `src/audio_dsp/`, `src/sync_server/` |
| **Laksh Kachure** | Acoustic Cradle Enclosure, Power Setup, Stage 2 PDF & Demo Video | Enclosure, `docs/` |

---

## 2. What Has Been Done (Completed)
- [x] **Stage 1 Approved:** Shortlisted for Stage 2 Prototype Phase (deadline: 5 Jan 2027).
- [x] **Architecture Finalized (Fail-Proof v2):** Dual-band acoustic protocol (`18.5/19.5 kHz` + `3.2/4.0 kHz`), 3-layer double-spend defense, torn-write-proof NVS ledger, and hybrid R307/PIN auth.
- [x] **Repository Cleaned:** Focused 100% on DhvaniPay prototype (`docs/` and `src/`).
- [x] **Hardware Wiring Guide:** Conflict-free ESP32 38-pin GPIO map written (`docs/STAGE2_HARDWARE_AND_BUILD_GUIDE.md`).
- [x] **Phone Audio Sender Built:** Offline Airplane-Mode BFSK + CRC-8 generator (`src/audio_dsp/dhvanipay_phone_sender.html`).

---

## 3. What Is To Be Done (Stage 2 Sprint Checklist)

### Week 1 (6–12 Dec): Parts & Audio Core
- [ ] Order ₹1,929 BOM components (ESP32, R307, 16×2 I2C LCD, MAX9814, 4×4 Keypad, LEDs, Buzzer) — *Owner: Nakul / Laksh*
- [ ] Write & flash ESP32 Goertzel Dual-Band Decoder (`GPIO 34` / ADC1 DMA) — *Owner: Raj*
- [ ] Test `dhvanipay_phone_sender.html` in Airplane Mode on Android & feature phone speakers — *Owner: Soumik*

### Week 2 (13–19 Dec): Biometrics, Keypad & NVS Ledger
- [ ] Wire R307 (`GPIO 16/17`), 16×2 I2C LCD (`GPIO 21/22`), 4×4 Keypad, Buzzer & LEDs — *Owner: Nakul*
- [ ] Implement R307 `<1s` enrollment/matching + 4-digit walk-in PIN fallback — *Owner: Raj*
- [ ] Implement ESP32 NVS ping-pong atomic counter with CRC-32 + `R_merchant` anti-replay check — *Owner: Raj*

### Week 3 (20–26 Dec): Bank Sync & 30% Evidence Benchmarks
- [ ] Build `src/sync_server/bank_sync_server.py` (Merkle root verification + live dashboard) — *Owner: Soumik*
- [ ] Run **Distance Test** (20 chirps each at 5 cm, 15 cm, 30 cm) & log CSV — *Owner: Nakul / Soumik*
- [ ] Run **75 dB Mandi Noise Stress Test** (Tier 1 vs Tier 2) & log CSV — *Owner: Nakul / Soumik*
- [ ] Run **Replay Attack Test** (10 recorded playback attempts -> verify 10/10 rejected) — *Owner: Raj*
- [ ] Run **Power-Cut Torn-Write Test** (5 mid-tx USB disconnects -> verify NVS integrity) — *Owner: Raj*

### Week 4 (27 Dec – 4 Jan): Enclosure, Video & Submission
- [ ] Build 5–8 cm top acoustic alignment cradle enclosure — *Owner: Laksh*
- [ ] Shoot 3–5 min Stage 2 demo video (walkthrough + Airplane Mode pay + Replay reject + Bank sync) — *Owner: All*
- [ ] Verify YouTube Unlisted / Drive link in Incognito window — *Owner: Laksh*
- [ ] Compile 6–10 slide Stage 2 Evidence PDF & submit on SciX before **5 Jan 2027** — *Owner: All*

---

## 4. Known Issues & Blockers Log

*(Update this table whenever you hit a hardware/software bug!)*

| ID | Component | Issue / Observation | Owner | Status |
|---|---|---|---|---|
| `ISS-01` | Hardware Procurement | Awaiting delivery of ESP32, R307, MAX9814, LCD, and Keypad. | Nakul / Laksh | **Open** |
| `ISS-02` | Feature Phone Audio | Basic RTOS phones roll off above 8–12 kHz; requires testing Tier 2 (`3.2/4.0 kHz`) on actual keypad hardware. | Soumik | **To Test** |
| `ISS-03` | ESP32 ADC2 Conflict | Wi-Fi disables ADC2; MAX9814 mic **must** remain on `GPIO 34` (ADC1). | Raj | **Mitigated in Pinout** |
