#include "utest.h"
#include "pc/slst_wide.h"

/* 10 11 12 13 to 20 10 12 21: 11 (place 1) and 13 (place 3) removed, 20 put at place 0 and 21 at place 3 */
static const uint16_t change[] = { 2, 1, 11, 3, 13, 2, 0, 20, 3, 21 };
static const uint16_t before[] = { 10, 11, 12, 13 };
static const uint16_t after[] = { 20, 10, 12, 21 };

UTEST(slst_wide, a_wide_change_takes_a_list_to_the_next) {
  uint16_t out[8];

  ASSERT_EQ(4, SlstWideApply(change, 10, before, 4, out, 8, SLST_WIDE_FORWARD));
  ASSERT_EQ(0, memcmp(after, out, sizeof(after)));
}

UTEST(slst_wide, a_wide_change_takes_the_next_list_back) {
  uint16_t out[8];

  ASSERT_EQ(4, SlstWideApply(change, 10, after, 4, out, 8, SLST_WIDE_BACK));
  ASSERT_EQ(0, memcmp(before, out, sizeof(before)));
}

UTEST(slst_wide, a_list_reaches_past_4095_places) {
  static uint16_t big[5000], out[5001];
  uint16_t add[] = { 0, 1, 4800, 99 }; /* nothing removed; 99 put at place 4800 */
  int i;

  for (i=0;i<5000;i++)
    big[i] = (uint16_t)i;
  ASSERT_EQ(5001, SlstWideApply(add, 4, big, 5000, out, 5001, SLST_WIDE_FORWARD));
  ASSERT_EQ(99, out[4800]);
  ASSERT_EQ(4800, out[4801]);
}

UTEST(slst_wide, a_change_that_would_overrun_the_list_isnt_applied) {
  uint16_t out[3];

  ASSERT_EQ(-1, SlstWideApply(change, 10, before, 4, out, 3, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, a_change_shorter_than_its_counts_isnt_applied) {
  uint16_t out[8];

  ASSERT_EQ(-1, SlstWideApply(change, 6, before, 4, out, 8, SLST_WIDE_FORWARD));
}
