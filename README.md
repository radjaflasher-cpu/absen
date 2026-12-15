# Absensi ESP32

Sistem absensi RFID berbasis ESP32 + LCD I2C 16x2 + sinkron Google Sheets.

## Struktur
- Folder sketch **harus** bernama `Absensi_ESP32` agar Arduino IDE mau membuka `Absensi_ESP32.ino`.
- `google/Code.gs` adalah Apps Script sisi server, deploy terpisah sebagai Web App (`/exec`).

## Library
- MFRC522 (miguelbalboa)
- LiquidCrystal_I2C
- ArduinoJson 7.x
- WebSockets (Links2004)
- ESP32 core 3.x

## Alur
1. Tekan tombol GPIO4 → AP `Absensi-Enroll` menyala, captive portal terbuka.
2. Isi Wi-Fi STA, URL server, personil, dan jadwal.
3. Tekan tombol lagi → AP mati, perangkat masuk mode absensi (STA).

## Catatan
- WebSocket memakai token sesi yang dibuat ulang tiap masuk mode enroll.
- Antrean absensi disimpan di LittleFS dan dikirim ulang otomatis sampai berhasil.
- Pembagi baterai 100k+100k; untuk akurasi lebih baik turunkan ke 10k+10k + kapasitor 100nF.