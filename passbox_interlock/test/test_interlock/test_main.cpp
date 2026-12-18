// Uji logika interlock di PC:  pio test -e native
#include <unity.h>
#include "interlock.h"

static Interlock il;
static uint32_t t;

static InterlockOutputs step(bool aClosed, bool bClosed, bool led = false, bool uv = false, uint32_t dt = 10) {
  t += dt;
  InterlockInputs in = {aClosed, bClosed, led, uv};
  return il.update(in, t);
}

void setUp() { t = 1000; il.begin(t); }
void tearDown() {}

void test_idle_both_free_green() {
  auto o = step(true, true);
  TEST_ASSERT_FALSE(o.lockA); TEST_ASSERT_FALSE(o.lockB);
  TEST_ASSERT_TRUE(o.greenA); TEST_ASSERT_TRUE(o.greenB);
  TEST_ASSERT_FALSE(o.redA);  TEST_ASSERT_FALSE(o.redB);
}

void test_open_a_locks_b() {
  auto o = step(false, true);
  TEST_ASSERT_FALSE(o.lockA); TEST_ASSERT_TRUE(o.lockB);
  TEST_ASSERT_TRUE(o.greenA); TEST_ASSERT_TRUE(o.redB);
  TEST_ASSERT_FALSE(o.greenB); TEST_ASSERT_FALSE(o.redA);
}

void test_open_b_locks_a() {
  auto o = step(true, false);
  TEST_ASSERT_TRUE(o.lockA); TEST_ASSERT_FALSE(o.lockB);
  TEST_ASSERT_TRUE(o.redA); TEST_ASSERT_TRUE(o.greenB);
}

void test_release_delay_after_close() {
  step(false, true);
  auto o = step(true, true);                 // A baru ditutup
  TEST_ASSERT_TRUE(o.lockB);                 // B masih terkunci
  TEST_ASSERT_FALSE(o.lockA);
  o = step(true, true, false, false, RELEASE_DELAY_MS);
  TEST_ASSERT_FALSE(o.lockA); TEST_ASSERT_FALSE(o.lockB);
  TEST_ASSERT_TRUE(o.greenA); TEST_ASSERT_TRUE(o.greenB);
}

void test_led_toggle_any_time() {
  auto o = step(false, true, true);
  TEST_ASSERT_TRUE(o.led);
  o = step(false, true);
  TEST_ASSERT_TRUE(o.led);
  o = step(true, true, true);
  TEST_ASSERT_FALSE(o.led);
}

void test_uv_locks_both_and_times_out() {
  auto o = step(true, true, false, true);
  TEST_ASSERT_TRUE(o.uv);
  TEST_ASSERT_TRUE(o.lockA); TEST_ASSERT_TRUE(o.lockB);
  TEST_ASSERT_TRUE(o.redA);  TEST_ASSERT_TRUE(o.redB);
  TEST_ASSERT_FALSE(o.greenA); TEST_ASSERT_FALSE(o.greenB);
  o = step(true, true, false, false, UV_DURATION_MS);
  TEST_ASSERT_FALSE(o.uv);
  TEST_ASSERT_FALSE(o.lockA); TEST_ASSERT_FALSE(o.lockB);
}

void test_uv_button_toggles_off() {
  step(true, true, false, true);
  auto o = step(true, true, false, true);
  TEST_ASSERT_FALSE(o.uv);
}

void test_uv_rejected_when_door_open() {
  auto o = step(false, true, false, true);
  TEST_ASSERT_FALSE(o.uv);
  TEST_ASSERT_TRUE(o.lockB);
}

void test_uv_off_if_door_forced_open() {
  step(true, true, false, true);
  auto o = step(false, true);
  TEST_ASSERT_FALSE(o.uv);
}

void test_both_open_fault_no_green() {
  auto o = step(false, false);
  TEST_ASSERT_FALSE(o.greenA); TEST_ASSERT_FALSE(o.greenB);
  TEST_ASSERT_FALSE(o.uv);
}

void test_debouncer() {
  Debouncer d; d.begin(false, 0);
  TEST_ASSERT_FALSE(d.update(true, 10));
  TEST_ASSERT_FALSE(d.update(false, 20));    // pantulan
  TEST_ASSERT_FALSE(d.update(true, 30));
  TEST_ASSERT_TRUE(d.update(true, 30 + DEBOUNCE_MS));
  TEST_ASSERT_TRUE(d.value());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_idle_both_free_green);
  RUN_TEST(test_open_a_locks_b);
  RUN_TEST(test_open_b_locks_a);
  RUN_TEST(test_release_delay_after_close);
  RUN_TEST(test_led_toggle_any_time);
  RUN_TEST(test_uv_locks_both_and_times_out);
  RUN_TEST(test_uv_button_toggles_off);
  RUN_TEST(test_uv_rejected_when_door_open);
  RUN_TEST(test_uv_off_if_door_forced_open);
  RUN_TEST(test_both_open_fault_no_green);
  RUN_TEST(test_debouncer);
  return UNITY_END();
}
