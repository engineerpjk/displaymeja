#pragma once
// =====================================================================
//  KONFIGURASI MODUL INTERLOCK PASSBOX
//  Ubah nilai di file ini saja; logika ada di interlock.h
// =====================================================================

// ---------------- PIN ----------------
#if defined(ARDUINO_ARCH_ESP32)
// ESP32 DevKit V1
//  Input (INPUT_PULLUP, kontak ke GND)
#define PIN_DOOR_A        32   // sensor switch pintu A (luar)
#define PIN_DOOR_B        33   // sensor switch pintu B (dalam)
#define PIN_BTN_LED       25   // tombol ON/OFF lampu LED
#define PIN_BTN_UV        26   // tombol ON/OFF lampu UV
//  Output relay
#define PIN_RELAY_LOCK_A  16   // magnetic lock pintu A
#define PIN_RELAY_LOCK_B  17   // magnetic lock pintu B
#define PIN_RELAY_LED     18   // lampu LED
#define PIN_RELAY_UV      19   // lampu UV
//  Output indikator
#define PIN_IND_RED_A     21
#define PIN_IND_GREEN_A   22
#define PIN_IND_RED_B     23
#define PIN_IND_GREEN_B   27
#else
// Arduino Nano / Uno
#define PIN_DOOR_A        2
#define PIN_DOOR_B        3
#define PIN_BTN_LED       4
#define PIN_BTN_UV        5
#define PIN_RELAY_LOCK_A  6
#define PIN_RELAY_LOCK_B  7
#define PIN_RELAY_LED     8
#define PIN_RELAY_UV      9
#define PIN_IND_RED_A     10
#define PIN_IND_GREEN_A   11
#define PIN_IND_RED_B     12
#define PIN_IND_GREEN_B   13
#endif

// ---------------- LEVEL LOGIKA ----------------
// Modul relay umum (SRD-05VDC, optocoupler) aktif LOW -> true
#define RELAY_ACTIVE_LOW      true
// Indikator lewat transistor/ULN2003 atau LED langsung -> false (aktif HIGH)
#define INDICATOR_ACTIVE_LOW  false
// Sensor pintu: true jika kontak TERTUTUP (ke GND) saat pintu tertutup
// (reed switch NO + magnet, atau limit switch NO yang ditekan pintu).
// Pakai kontak NC? set false.
#define DOOR_CLOSED_IS_LOW    true

// ---------------- WAKTU ----------------
#define DEBOUNCE_MS           40UL
// Jeda setelah kedua pintu tertutup sebelum pintu lain dibuka kuncinya
#define RELEASE_DELAY_MS      1500UL
// Lama siklus UV, setelah itu mati otomatis (15 menit)
#define UV_DURATION_MS        (15UL * 60UL * 1000UL)
// Periode kedip indikator saat kondisi fault / UV ditolak
#define BLINK_PERIOD_MS       500UL
// Lama indikator merah berkedip saat UV ditolak karena pintu terbuka
#define UV_REJECT_BLINK_MS    2000UL
