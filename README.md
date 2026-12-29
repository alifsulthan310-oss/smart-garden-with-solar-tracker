# 🌱 Smart Garden with Solar Tracker

Alat kebun berbasis **Arduino Uno** yang menyiram tanaman secara otomatis saat tanah kering, sekaligus menggerakkan panel surya mengikuti arah cahaya.
## Foto alat

![Alat smart garden](foto-alat.jpg)

## Demo solar tracker

![Demo solar tracker](demo-tracker.gif)
## Fitur

- Penyiraman otomatis berdasarkan kelembapan tanah: mulai di bawah 35%, berhenti di 60%
- Pengaman pompa: maksimal 10 detik sekali siram, lalu jeda 30 detik agar air meresap
- Solar tracker dengan 2 sensor LDR dan servo
- Penyiraman dan tracker berjalan bersamaan (`millis()`, bukan `delay()` panjang)
- Perintah Serial: `p` siram manual 3 detik, `s` hentikan pompa
- Laporan status dan baris data CSV lewat Serial (115200 baud)

## Komponen

| Komponen | Pin |
|---|---|
| Arduino Uno + Sensor Shield V5.0 | - |
| LDR 1 | A0 |
| LDR 2 | A1 |
| Sensor kelembapan tanah kapasitif v2.0 | A2 |
| Servo SG90 | D4 |
| Relay (pompa), aktif HIGH | D7 |

## Cara pakai

1. Buka file `.ino` di Arduino IDE
2. Pilih board **Arduino Uno**, lalu upload
3. Buka Serial Monitor di **115200 baud**
4. Kalibrasi sensor tanah: sesuaikan `NILAI_KERING` dan `NILAI_BASAH` dengan nilai `raw` yang terbaca

## Catatan

Panel surya pada alat ini hanya untuk demonstrasi tracking, tidak dipakai mengisi daya.

## Pengembang

**Alif Sulthan**
