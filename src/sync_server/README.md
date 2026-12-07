# `src/sync_server/` — Local Bank / RBI e₹ Batch Sync Server
**Owner:** Raj Patil (with Nakul Yawalkar for ESP32 Wi-Fi integration)

## What Has Been Done
- [x] Defined `<2 KB` Merkle root batch sync payload and cross-merchant double-spend clawback logic.

## What Is To Be Done
- [ ] Build `bank_sync_server.py` (lightweight Python HTTP server + live web dashboard):
  - [ ] Receive JSON batch receipts + Merkle root from ESP32 over Wi-Fi hotspot
  - [ ] Recompute SHA-256 Merkle root to verify receipt integrity
  - [ ] Detect duplicate `(payer_id, seq_payer)` across merchants and flag clawback alerts
  - [ ] Display live merchant settled balance for the Stage 2 demo video

## Known Issues / Notes
- None yet (awaiting ESP32 Wi-Fi HTTP POST integration in Week 3).
