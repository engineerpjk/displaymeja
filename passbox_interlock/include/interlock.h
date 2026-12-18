#pragma once
// =====================================================================
//  LOGIKA INTERLOCK PASSBOX (murni, tanpa Arduino API -> bisa diuji di PC)
//
//  Aturan:
//   1. Kedua pintu tertutup (stabil > RELEASE_DELAY_MS) -> kedua maglock
//      lepas, kedua indikator HIJAU (pintu mana pun boleh dibuka).
//   2. Satu pintu terbuka -> maglock pintu seberang mengunci.
//      Indikator pintu terbuka HIJAU, pintu seberang MERAH.
//   3. Setelah pintu ditutup, pintu seberang tetap terkunci selama
//      RELEASE_DELAY_MS (anti dibuka bersamaan).
//   4. UV hanya bisa ON jika kedua pintu tertutup. Selama UV ON kedua
//      pintu terkunci dan kedua indikator MERAH. UV mati otomatis setelah
//      UV_DURATION_MS, atau ditekan lagi, atau jika ada pintu terbuka paksa.
//   5. Tombol UV ditekan saat pintu terbuka -> ditolak, merah berkedip.
//   6. Kedua pintu terbuka bersamaan (fault) -> kedua merah berkedip.
//   7. Lampu LED bebas ON/OFF kapan saja.
// =====================================================================
#include <stdint.h>
#include "config.h"

struct InterlockInputs {
  bool doorAClosed;     // sudah di-debounce
  bool doorBClosed;
  bool btnLedPressed;   // true hanya 1 siklus saat tombol ditekan (edge)
  bool btnUvPressed;
};

struct InterlockOutputs {
  bool lockA, lockB;    // true = maglock ON (mengunci)
  bool led, uv;
  bool redA, greenA, redB, greenB;
};

enum DoorSide : uint8_t { SIDE_NONE = 0, SIDE_A, SIDE_B };

class Interlock {
 public:
  void begin(uint32_t now) {
    ledOn_ = false;
    uvOn_ = false;
    uvStart_ = 0;
    bothClosedSince_ = now;
    // Saat power on: anggap sudah lama tertutup supaya tidak menunggu delay
    bothClosedStable_ = true;
    lastOpened_ = SIDE_NONE;
    uvRejectUntil_ = 0;
    uvRejectActive_ = false;
  }

  InterlockOutputs update(const InterlockInputs& in, uint32_t now) {
    const bool bothClosed = in.doorAClosed && in.doorBClosed;

    // --- lacak pintu terakhir dibuka & kestabilan kondisi tertutup ---
    if (!in.doorAClosed && in.doorBClosed) lastOpened_ = SIDE_A;
    if (!in.doorBClosed && in.doorAClosed) lastOpened_ = SIDE_B;

    if (!bothClosed) {
      bothClosedStable_ = false;
      bothClosedSince_ = now;
    } else if (!bothClosedStable_ && (now - bothClosedSince_) >= RELEASE_DELAY_MS) {
      bothClosedStable_ = true;
      lastOpened_ = SIDE_NONE;
    }

    // --- tombol LED: toggle bebas ---
    if (in.btnLedPressed) ledOn_ = !ledOn_;

    // --- UV ---
    if (uvOn_ && !bothClosed) uvOn_ = false;                       // pintu dibuka paksa
    if (uvOn_ && (now - uvStart_) >= UV_DURATION_MS) uvOn_ = false;  // timer habis
    if (in.btnUvPressed) {
      if (uvOn_) {
        uvOn_ = false;
      } else if (bothClosed) {
        uvOn_ = true;
        uvStart_ = now;
      } else {
        uvRejectActive_ = true;
        uvRejectUntil_ = now + UV_REJECT_BLINK_MS;
      }
    }
    if (uvRejectActive_ && (int32_t)(now - uvRejectUntil_) >= 0) uvRejectActive_ = false;

    const bool blink = ((now / BLINK_PERIOD_MS) % 2) == 0;

    InterlockOutputs o = {};
    o.led = ledOn_;
    o.uv = uvOn_;

    if (uvOn_) {
      o.lockA = o.lockB = true;
      o.redA = o.redB = true;
    } else if (!in.doorAClosed && !in.doorBClosed) {
      // fault: kedua pintu terbuka
      o.redA = o.redB = blink;
    } else if (!in.doorAClosed) {
      o.lockB = true;
      o.greenA = true;
      o.redB = true;
    } else if (!in.doorBClosed) {
      o.lockA = true;
      o.greenB = true;
      o.redA = true;
    } else if (!bothClosedStable_) {
      // jeda setelah pintu ditutup: pintu seberang masih terkunci
      if (lastOpened_ == SIDE_A) { o.lockB = true; o.redB = true; o.greenA = true; }
      else if (lastOpened_ == SIDE_B) { o.lockA = true; o.redA = true; o.greenB = true; }
      else { o.lockA = o.lockB = true; o.redA = o.redB = true; }
    } else {
      o.greenA = o.greenB = true;
    }

    if (uvRejectActive_) {
      // tandai tombol UV ditolak: indikator merah pintu terkunci berkedip
      if (o.redA) o.redA = blink;
      if (o.redB) o.redB = blink;
    }
    return o;
  }

  bool uvOn() const { return uvOn_; }
  bool ledOn() const { return ledOn_; }
  uint32_t uvRemainingMs(uint32_t now) const {
    if (!uvOn_) return 0;
    uint32_t el = now - uvStart_;
    return el >= UV_DURATION_MS ? 0 : UV_DURATION_MS - el;
  }

 private:
  bool ledOn_ = false;
  bool uvOn_ = false;
  uint32_t uvStart_ = 0;
  uint32_t bothClosedSince_ = 0;
  bool bothClosedStable_ = true;
  DoorSide lastOpened_ = SIDE_NONE;
  uint32_t uvRejectUntil_ = 0;
  bool uvRejectActive_ = false;
};

// Debounce sederhana untuk satu input digital
class Debouncer {
 public:
  void begin(bool raw, uint32_t now) { stable_ = last_ = raw; changedAt_ = now; }
  // return true jika nilai stabil berubah
  bool update(bool raw, uint32_t now) {
    if (raw != last_) { last_ = raw; changedAt_ = now; }
    if (raw != stable_ && (now - changedAt_) >= DEBOUNCE_MS) { stable_ = raw; return true; }
    return false;
  }
  bool value() const { return stable_; }
 private:
  bool stable_ = false, last_ = false;
  uint32_t changedAt_ = 0;
};
