# `src/firmware/` — ESP32 Micro-POS Firmware
**Owners (Software):** Raj Patil (DSP & Security) & Laksh Kachure (UI, Peripherals & Sync)  
**Hardware Verification:** Nakul Yawalkar & Soumik Das

## What Has Been Done
- [x] Defined conflict-free ESP32 38-pin GPIO mapping (MAX9814 on ADC1 `GPIO 34`, R307 on UART2 `GPIO 16/17`, LCD on I2C `GPIO 21/22`).
- [x] Designed dual-core FreeRTOS split (Core 1: 44.1 kHz Goertzel DSP; Core 0: UI, R307, NVS, Wi-Fi sync).

## What Is To Be Done
- [ ] `dhvanipay_pos.ino` — Main dual-core ESP32 firmware:
  - [ ] I2S-ADC DMA 44.1 kHz sampler + 4-frequency Goertzel decoder (`18.5/19.5 kHz` & `3.2/4.0 kHz`)
  - [ ] `CRC-8 (0x07)` frame parser & `R_merchant` challenge verifier
  - [ ] R307 UART biometric match + 4×4 keypad 4-digit PIN fallback
  - [ ] ESP32 NVS ping-pong atomic counter with `CRC-32`
  - [ ] Wi-Fi SHA-256 Merkle root batch sync (`#` key)

## Known Issues / Notes
- **ADC2 + Wi-Fi Conflict:** Never move MAX9814 off ADC1 (`GPIO 34`), or Wi-Fi Merkle sync will break audio capture.
- **Strapping Pins:** Avoid `GPIO 0, 2, 12, 15` for keypad/LCD to prevent boot failures.
