# Modul Interlock Passbox

Firmware pengendali passbox 2 pintu: interlock dengan **magnetic lock**, **sensor switch** pintu,
**indikator merah/hijau** tiap pintu, serta tombol **ON/OFF lampu LED** dan **lampu UV**.
Bisa dipakai di **ESP32 DevKit V1** atau **Arduino Nano/Uno** (pin otomatis menyesuaikan).

## Cara kerja

| Kondisi | Maglock A | Maglock B | Indikator A | Indikator B |
|---|---|---|---|---|
| Kedua pintu tertutup (siaga) | lepas | lepas | HIJAU | HIJAU |
| Pintu A terbuka | lepas | **kunci** | HIJAU | MERAH |
| Pintu B terbuka | **kunci** | lepas | MERAH | HIJAU |
| Pintu baru ditutup (jeda 1,5 dtk) | pintu seberang tetap terkunci | | | |
| UV menyala | **kunci** | **kunci** | MERAH | MERAH |
| Kedua pintu terbuka (fault) | lepas | lepas | MERAH kedip | MERAH kedip |

**Lampu UV**
- Tombol UV hanya menyalakan UV jika **kedua pintu tertutup**. Kalau ada pintu terbuka, perintah ditolak dan indikator merah berkedip 2 detik.
- Selama UV menyala kedua pintu terkunci.
- UV mati jika: tombol UV ditekan lagi, timer habis (default **15 menit**), atau ada pintu yang terbuka paksa.

**Lampu LED**: tombol toggle, bisa ON/OFF kapan saja.

Semua waktu (jeda, durasi UV, debounce) dan level logika diatur di [`include/config.h`](include/config.h).

## Pin

| Fungsi | ESP32 DevKit V1 | Arduino Nano | Keterangan |
|---|---|---|---|
| Sensor pintu A | GPIO32 | D2 | switch ke GND, INPUT_PULLUP |
| Sensor pintu B | GPIO33 | D3 | switch ke GND, INPUT_PULLUP |
| Tombol LED | GPIO25 | D4 | push button NO ke GND |
| Tombol UV | GPIO26 | D5 | push button NO ke GND |
| Relay maglock A | GPIO16 | D6 | relay CH1 |
| Relay maglock B | GPIO17 | D7 | relay CH2 |
| Relay lampu LED | GPIO18 | D8 | relay CH3 |
| Relay lampu UV | GPIO19 | D9 | relay CH4 |
| Indikator merah A | GPIO21 | D10 | |
| Indikator hijau A | GPIO22 | D11 | |
| Indikator merah B | GPIO23 | D12 | |
| Indikator hijau B | GPIO27 | D13 | |

## Wiring

```
                 +---------------------+
 Sensor A  ------| IN  A          RLY1 |---- Maglock A (12/24 VDC)
 Sensor B  ------| IN  B          RLY2 |---- Maglock B (12/24 VDC)
 Tombol LED -----| IN  LED        RLY3 |---- Lampu LED (220 VAC / 12 VDC)
 Tombol UV  -----| IN  UV         RLY4 |---- Lampu UV  (220 VAC, lewat ballast)
 (semua ke GND)  |                     |
                 |  ESP32 / Nano       |---- ULN2003 / transistor ---- Pilot lamp
                 |                     |     merah A, hijau A, merah B, hijau B
                 +---------------------+
```

Catatan hardware:
- **Relay 4 channel 5V** (modul optocoupler umum, aktif LOW -> `RELAY_ACTIVE_LOW true`).
  Untuk ESP32 pilih modul relay yang bisa di-trigger 3,3V, atau beri jumper JD-VCC terpisah.
- **Magnetic lock** (mis. 180 kg / 280 kg, 12 VDC): pakai kontak **NO** relay sehingga
  maglock *fail-safe* (listrik padam = pintu bisa dibuka). Pasang **dioda flyback** (1N4007)
  paralel terbalik di terminal maglock.
- **Sensor switch**: reed switch magnetik atau limit switch. Default kontak tertutup saat pintu
  tertutup (`DOOR_CLOSED_IS_LOW true`). Kabel panjang? Tambah RC filter 1k + 100nF.
- **Indikator**: LED 5 mm langsung (resistor 220-330 Ohm) atau pilot lamp 12/24V lewat
  ULN2003 (aktif HIGH -> `INDICATOR_ACTIVE_LOW false`).
- Lampu UV 220 VAC: relay minimal 10A, pakai sekring, dan pastikan ground panel terhubung.

## Build & upload (PlatformIO)

```bash
cd passbox_interlock
pio run -e esp32dev -t upload     # ESP32
pio run -e nano -t upload         # Arduino Nano
pio device monitor                # log status tiap 1 detik
pio test -e native                # uji logika interlock di PC
```

Di Arduino IDE: salin `include/config.h`, `include/interlock.h`, dan isi `src/main.cpp`
(sebagai `passbox_interlock.ino`) ke satu folder sketch.
