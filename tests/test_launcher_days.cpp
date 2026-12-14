#include "utest.h"
#include "launcher/days.h"

static void ExpectReadableDay(int *utest_result, const char *day, const char *expected) {
  char text[READABLE_DAY_MAX];

  ReadableDay(day, text, sizeof(text));
  EXPECT_STREQ(expected, text);
}

UTEST(launcher_days, a_day_reads_as_its_day_month_and_year) {
  ExpectReadableDay(utest_result, "2025-12-05", "5th Dec, 2025");
}

UTEST(launcher_days, a_days_ordinal_ends_as_it_is_said) {
  ExpectReadableDay(utest_result, "2026-01-01", "1st Jan, 2026");
  ExpectReadableDay(utest_result, "2026-02-22", "22nd Feb, 2026");
  ExpectReadableDay(utest_result, "2026-03-23", "23rd Mar, 2026");
  ExpectReadableDay(utest_result, "2026-04-11", "11th Apr, 2026");
  ExpectReadableDay(utest_result, "2026-05-12", "12th May, 2026");
  ExpectReadableDay(utest_result, "2026-06-13", "13th Jun, 2026");
  ExpectReadableDay(utest_result, "2026-07-31", "31st Jul, 2026");
}

UTEST(launcher_days, a_day_in_month_13_is_left_as_it_is) {
  ExpectReadableDay(utest_result, "2026-13-05", "2026-13-05");
}

UTEST(launcher_days, a_day_in_month_0_is_left_as_it_is) {
  ExpectReadableDay(utest_result, "2026-00-05", "2026-00-05");
}

UTEST(launcher_days, day_0_of_a_month_is_left_as_it_is) {
  ExpectReadableDay(utest_result, "2026-12-00", "2026-12-00");
}

UTEST(launcher_days, day_32_of_a_month_is_left_as_it_is) {
  ExpectReadableDay(utest_result, "2026-12-32", "2026-12-32");
}

UTEST(launcher_days, a_day_whose_year_isnt_digits_is_left_as_it_is) {
  ExpectReadableDay(utest_result, "20x6-12-05", "20x6-12-05");
}

UTEST(launcher_days, a_day_without_dashes_is_left_as_it_is) {
  ExpectReadableDay(utest_result, "2026/12/05", "2026/12/05");
}

UTEST(launcher_days, text_that_isnt_a_day_is_left_as_it_is) {
  ExpectReadableDay(utest_result, "soon", "soon");
}
