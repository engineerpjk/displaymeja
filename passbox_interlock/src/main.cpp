// =====================================================================
//  MODUL INTERLOCK PASSBOX
//  - 2 pintu dengan sensor switch + magnetic lock
//  - Indikator merah/hijau tiap pintu
//  - Tombol ON/OFF lampu LED & lampu UV (UV dengan timer & pengaman pintu)
//  Konfigurasi pin & waktu: include/config.h
//  Logika interlock:        include/interlock.h
// =====================================================================
#include <Arduino.h>
#include "config.h"
#include "interlock.h"

static Interlock interlock;
static Debouncer dbDoorA, dbDoorB, dbBtnLed, dbBtnUv;

static inline void writeRelay(uint8_t pin, bool on) {
  digitalWrite(pin, (on != RELAY_ACTIVE_LOW) ? HIGH : LOW);
}
static inline void writeIndicator(uint8_t pin, bool on) {
  digitalWrite(pin, (on != INDICATOR_ACTIVE_LOW) ? HIGH : LOW);
}
static inline bool readDoorClosed(uint8_t pin) {
  bool low = digitalRead(pin) == LOW;
  return DOOR_CLOSED_IS_LOW ? low : !low;
}
static inline bool readButtonDown(uint8_t pin) { return digitalRead(pin) == LOW; }

static void applyOutputs(const InterlockOutputs& o) {
  writeRelay(PIN_RELAY_LOCK_A, o.lockA);
  writeRelay(PIN_RELAY_LOCK_B, o.lockB);
  writeRelay(PIN_RELAY_LED, o.led);
  writeRelay(PIN_RELAY_UV, o.uv);
  writeIndicator(PIN_IND_RED_A, o.redA);
  writeIndicator(PIN_IND_GREEN_A, o.greenA);
  writeIndicator(PIN_IND_RED_B, o.redB);
  writeIndicator(PIN_IND_GREEN_B, o.greenB);
}

void setup() {
  Serial.begin(115200);

  // Set level OFF dulu sebelum pinMode OUTPUT agar relay tidak "klik" saat boot
  const uint8_t relays[] = {PIN_RELAY_LOCK_A, PIN_RELAY_LOCK_B, PIN_RELAY_LED, PIN_RELAY_UV};
  for (uint8_t p : relays) { writeRelay(p, false); pinMode(p, OUTPUT); writeRelay(p, false); }
  const uint8_t inds[] = {PIN_IND_RED_A, PIN_IND_GREEN_A, PIN_IND_RED_B, PIN_IND_GREEN_B};
  for (uint8_t p : inds) { pinMode(p, OUTPUT); writeIndicator(p, false); }

  pinMode(PIN_DOOR_A, INPUT_PULLUP);
  pinMode(PIN_DOOR_B, INPUT_PULLUP);
  pinMode(PIN_BTN_LED, INPUT_PULLUP);
  pinMode(PIN_BTN_UV, INPUT_PULLUP);

  const uint32_t now = millis();
  dbDoorA.begin(readDoorClosed(PIN_DOOR_A), now);
  dbDoorB.begin(readDoorClosed(PIN_DOOR_B), now);
  dbBtnLed.begin(readButtonDown(PIN_BTN_LED), now);
  dbBtnUv.begin(readButtonDown(PIN_BTN_UV), now);
  interlock.begin(now);

  Serial.println(F("Passbox interlock siap"));
}

void loop() {
  const uint32_t now = millis();

  dbDoorA.update(readDoorClosed(PIN_DOOR_A), now);
  dbDoorB.update(readDoorClosed(PIN_DOOR_B), now);
  const bool ledEdge = dbBtnLed.update(readButtonDown(PIN_BTN_LED), now) && dbBtnLed.value();
  const bool uvEdge  = dbBtnUv.update(readButtonDown(PIN_BTN_UV), now) && dbBtnUv.value();

  InterlockInputs in;
  in.doorAClosed = dbDoorA.value();
  in.doorBClosed = dbDoorB.value();
  in.btnLedPressed = ledEdge;
  in.btnUvPressed = uvEdge;

  const InterlockOutputs out = interlock.update(in, now);
  applyOutputs(out);

  // Log status tiap 1 detik (Serial Monitor 115200)
  static uint32_t lastLog = 0;
  if (now - lastLog >= 1000UL) {
    lastLog = now;
    Serial.print(F("A:")); Serial.print(in.doorAClosed ? F("tutup") : F("BUKA"));
    Serial.print(F(" B:")); Serial.print(in.doorBClosed ? F("tutup") : F("BUKA"));
    Serial.print(F(" | lockA:")); Serial.print(out.lockA);
    Serial.print(F(" lockB:")); Serial.print(out.lockB);
    Serial.print(F(" | LED:")); Serial.print(out.led);
    Serial.print(F(" UV:")); Serial.print(out.uv);
    if (out.uv) { Serial.print(F(" sisa ")); Serial.print(interlock.uvRemainingMs(now) / 1000UL); Serial.print('s'); }
    Serial.println();
  }
}
