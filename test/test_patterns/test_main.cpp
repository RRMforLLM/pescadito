#include <unity.h>

#include "patterns.h"

using namespace pescadito;

void setUp() {}
void tearDown() {}

static int sum(Rgb c) { return c.r + c.g + c.b; }

void test_solid_is_exact_color() {
  const Show s = {Pattern::kSolid, {10, 200, 255}, 255};
  const Rgb c = lightColor(s, 46, 123456);
  TEST_ASSERT_EQUAL(10, c.r);
  TEST_ASSERT_EQUAL(200, c.g);
  TEST_ASSERT_EQUAL(255, c.b);
}

void test_zero_brightness_is_dark() {
  for (const PatternName& p : kPatterns) {
    const Show s = {p.pattern, {255, 255, 255}, 0};
    for (uint32_t ms = 0; ms < 6000; ms += 50) {
      TEST_ASSERT_EQUAL(0, sum(lightColor(s, 3, ms)));
    }
  }
}

void test_every_pattern_lights_up() {
  for (const PatternName& p : kPatterns) {
    const Show s = {p.pattern, {255, 255, 255}, 255};
    int brightest = 0;
    for (uint32_t ms = 0; ms < 6000; ms += 50) {
      const int v = sum(lightColor(s, 20, ms));
      if (v > brightest) brightest = v;
    }
    TEST_ASSERT_GREATER_THAN_MESSAGE(200, brightest, p.name);
  }
}

void test_blinks_at_most_three_per_second() {
  for (const PatternName& p : kPatterns) {
    const Show s = {p.pattern, {255, 255, 255}, 255};
    for (uint32_t start = 0; start < 6000; start += 50) {
      int rises = 0;
      for (uint32_t ms = start; ms < start + 1000; ms += 10) {
        if (sum(lightColor(s, 0, ms)) < 50 && sum(lightColor(s, 0, ms + 10)) > 700) rises++;
      }
      TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(3, rises, p.name);
    }
  }
}

void test_wave_differs_between_lights() {
  const Show s = {Pattern::kWave, {255, 0, 0}, 255};
  TEST_ASSERT_NOT_EQUAL(lightColor(s, 0, 1500).r, lightColor(s, 23, 1500).r);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_solid_is_exact_color);
  RUN_TEST(test_zero_brightness_is_dark);
  RUN_TEST(test_every_pattern_lights_up);
  RUN_TEST(test_blinks_at_most_three_per_second);
  RUN_TEST(test_wave_differs_between_lights);
  return UNITY_END();
}
