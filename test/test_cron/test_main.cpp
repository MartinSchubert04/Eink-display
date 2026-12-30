#include <initializer_list>
#include <unity.h>

#include "../../src/cron.h"

// Lunes 28 de diciembre de 2026, 10:24:30
constexpr time_t NOW = 1798453470;
constexpr time_t MIDNIGHT = NOW - (10 * 60 + 24) * 60 - 30;
constexpr time_t DAY = 86400;

static time_t at(int days, int hour, int minute) { return MIDNIGHT + days * DAY + (hour * 60 + minute) * 60; }

static void expect(const char *text, time_t when) {
  Cron cron;
  TEST_ASSERT_TRUE_MESSAGE(cron.parse(text), text);
  TEST_ASSERT_EQUAL_INT64_MESSAGE(when, cron.next(NOW), text);
}

void setUp() {}
void tearDown() {}

void test_next() {
  expect("* * * * *", at(0, 10, 25));
  expect("*/30 * * * *", at(0, 10, 30));
  expect("0 * * * *", at(0, 11, 0));
  expect("24 10 * * *", at(1, 10, 24));  // el minuto actual ya paso
  expect("0 */3 * * *", at(0, 12, 0));
  expect("0 8 * * *", at(1, 8, 0));
  expect("15,45 9-11 * * *", at(0, 10, 45));
  expect("  0 0 1 1 *  ", at(4, 0, 0));
  expect("5/20 * * * *", at(0, 10, 25));
}

void test_weekday() {
  expect("0 8 * * 1", at(7, 8, 0));
  expect("0 8 * * 0", at(6, 8, 0));
  expect("0 8 * * 7", at(6, 8, 0));
  expect("0 8 * * 1-5", at(1, 8, 0));
  expect("0 8 1 * 3", at(2, 8, 0));  // el 1 o un miercoles, lo primero que llegue
}

void test_invalid() {
  for (const char *text : {"", "* * * *", "* * * * * *", "60 * * * *", "* 24 * * *", "* * 0 * *", "* * * 13 *", "* * * * 8", "*/0 * * * *",
                           "5-1 * * * *", "a * * * *", "1, * * * *", "1- * * * *", "0 0 31 2 *", "999999999999 * * * *"}) {
    Cron cron;
    TEST_ASSERT_FALSE_MESSAGE(cron.parse(text), text);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_next);
  RUN_TEST(test_weekday);
  RUN_TEST(test_invalid);
  return UNITY_END();
}
