#include <unity.h>

#include "link_stats.h"
#include "protocol.h"

using namespace pescadito;

void setUp() {}
void tearDown() {}

void test_no_loss() {
  LinkStats s;
  for (uint32_t i = 100; i < 120; i++) s.onFrame(i, -60);
  const LinkWindow w = s.take();
  TEST_ASSERT_EQUAL(20, w.received);
  TEST_ASSERT_EQUAL(20, w.expected);
  TEST_ASSERT_EQUAL(-60, w.rssi);
  TEST_ASSERT_EQUAL(0, lossPercent(w.received, w.expected));
}

void test_gap_counts_as_loss() {
  LinkStats s;
  s.onFrame(1, -80);
  s.onFrame(4, -90);
  const LinkWindow w = s.take();
  TEST_ASSERT_EQUAL(2, w.received);
  TEST_ASSERT_EQUAL(4, w.expected);
  TEST_ASSERT_EQUAL(-85, w.rssi);
  TEST_ASSERT_EQUAL(50, lossPercent(w.received, w.expected));
}

void test_gap_across_windows() {
  LinkStats s;
  s.onFrame(1, -80);
  s.take();
  s.onFrame(3, -80);
  TEST_ASSERT_EQUAL(2, s.take().expected);
}

void test_silence_is_total_loss_and_not_counted_twice() {
  LinkStats s;
  s.onFrame(1, -80);
  s.take();
  const LinkWindow silent = s.take();
  TEST_ASSERT_EQUAL(100, lossPercent(silent.received, silent.expected));
  s.onFrame(500, -80);
  TEST_ASSERT_EQUAL(1, s.take().expected);
}

void test_central_restart() {
  LinkStats s;
  s.onFrame(5000, -50);
  s.onFrame(0, -50);
  s.onFrame(1, -50);
  TEST_ASSERT_EQUAL(3, s.take().expected);
}

void test_message_validation() {
  Frame f = {};
  f.header = makeHeader(kFrame);
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&f);
  TEST_ASSERT_TRUE(isMessage<Frame>(bytes, sizeof(f), kFrame));
  TEST_ASSERT_FALSE(isMessage<Frame>(bytes, sizeof(f) - 1, kFrame));
  TEST_ASSERT_FALSE(isMessage<Report>(bytes, sizeof(Report), kReport));
  f.header.version++;
  TEST_ASSERT_FALSE(isMessage<Frame>(bytes, sizeof(f), kFrame));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_no_loss);
  RUN_TEST(test_gap_counts_as_loss);
  RUN_TEST(test_gap_across_windows);
  RUN_TEST(test_silence_is_total_loss_and_not_counted_twice);
  RUN_TEST(test_central_restart);
  RUN_TEST(test_message_validation);
  return UNITY_END();
}
