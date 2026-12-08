# `src/sync_server/` — Local Bank / RBI e₹ Batch Sync Server
**Owner (Software):** Laksh Kachure (verified with Raj Patil)

## What Has Been Done
- [x] Built [`bank_sync_server.py`](bank_sync_server.py) — zero-dependency Python 3 HTTP server + live dark-mode dashboard (`http://localhost:5055`).
- [x] Implemented SHA-256 Merkle root verification over incoming offline receipt batches (`POST /api/sync`).
- [x] Implemented cross-merchant double-spend detection on `(payer_id, seq_payer)` with automatic wallet freeze & clawback alerts.
- [x] Built and passed [`test_sync_flow.py`](test_sync_flow.py) (3/3 automated tests passing: valid batch ₹200 settlement, tampered Merkle rejection, and cross-merchant double-spend clawback).

## How to Run & Check Yourself
```powershell
python src/sync_server/bank_sync_server.py
```
Then open **`http://localhost:5055`** in your browser, and in a second terminal run:
```powershell
python src/sync_server/test_sync_flow.py
```

## What Is To Be Done
- [ ] Point ESP32 Wi-Fi `#` batch sync HTTP POST to `http://<LAPTOP_IP>:5055/api/sync` once hardware is wired.

## Known Issues / Notes
- Uses port **`5055`** by default (avoids Windows reserved port `8080`). Override with `DHVANIPAY_PORT` env var if needed.
