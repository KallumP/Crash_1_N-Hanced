#include "utest.h"
#include "pc/slst_wide.h"
#include "slst_wide_cases.h"

#define LENGTH(a) ((int)(sizeof(a)/sizeof((a)[0])))

/* 10 11 12 13 to 20 10 12 21: runs of 11 (place 1) and 13 (place 3) removed, of 20 put at place 0 and 21 at 3 */
static const uint16_t change[] = { 2, 1, 1, 11, 3, 1, 13, 2, 0, 1, 20, 3, 1, 21 };
static const uint16_t before[] = { 10, 11, 12, 13 };
static const uint16_t after[] = { 20, 10, 12, 21 };

UTEST(slst_wide, a_wide_change_takes_a_list_to_the_next) {
  uint16_t out[8];

  ASSERT_EQ(4, SlstWideApply(change, 14, before, 4, out, 8, SLST_WIDE_FORWARD));
  ASSERT_EQ(0, memcmp(after, out, sizeof(after)));
}

UTEST(slst_wide, a_wide_change_takes_the_next_list_back) {
  uint16_t out[8];

  ASSERT_EQ(4, SlstWideApply(change, 14, after, 4, out, 8, SLST_WIDE_BACK));
  ASSERT_EQ(0, memcmp(before, out, sizeof(before)));
}

UTEST(slst_wide, a_list_reaches_past_4095_places) {
  static uint16_t big[5000], out[5001];
  uint16_t add[] = { 0, 1, 4800, 1, 99 }; /* nothing taken out; id 99 put in at place 4800, with a count */
  int i;

  for (i=0;i<5000;i++)
    big[i] = (uint16_t)i;
  ASSERT_EQ(5001, SlstWideApply(add, 5, big, 5000, out, 5001, SLST_WIDE_FORWARD));
  ASSERT_EQ(99, out[4800]);
  ASSERT_EQ(4800, out[4801]);
}

UTEST(slst_wide, a_change_that_would_overrun_the_list_isnt_applied) {
  uint16_t out[3];

  ASSERT_EQ(-1, SlstWideApply(change, 14, before, 4, out, 3, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, a_change_shorter_than_its_counts_isnt_applied) {
  uint16_t out[8];

  ASSERT_EQ(-1, SlstWideApply(change, 9, before, 4, out, 8, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, a_list_too_long_for_dst_isnt_applied_with_nothing_put_in) {
  static const uint16_t nothing[] = { 0, 0 };
  uint16_t out[3];

  ASSERT_EQ(-1, SlstWideApply(nothing, LENGTH(nothing), before, LENGTH(before), out, 3, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, an_id_put_in_past_the_end_of_the_list_isnt_applied) {
  static const uint16_t past[] = { 0, 1, SLST_WIDE_SINGLE | 9, 5 };
  uint16_t out[8];

  ASSERT_EQ(-1, SlstWideApply(past, LENGTH(past), before, LENGTH(before), out, 8, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, an_id_taken_out_past_the_end_of_the_list_isnt_applied) {
  static const uint16_t past[] = { 1, SLST_WIDE_SINGLE | 9, 5, 0 };
  uint16_t out[8];

  ASSERT_EQ(-1, SlstWideApply(past, LENGTH(past), before, LENGTH(before), out, 8, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, a_change_cut_before_a_lone_ids_id_isnt_applied) {
  static const uint16_t cut[] = { 0, 1, SLST_WIDE_SINGLE | 1 };
  uint16_t out[8];

  ASSERT_EQ(-1, SlstWideApply(cut, LENGTH(cut), before, LENGTH(before), out, 8, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, a_change_cut_before_a_runs_count_isnt_applied) {
  static const uint16_t cut[] = { 0, 1, 1, 0 }; /* cut after the place: the 0 past it isn't the change's */
  uint16_t out[8];

  ASSERT_EQ(-1, SlstWideApply(cut, LENGTH(cut) - 1, before, LENGTH(before), out, 8, SLST_WIDE_FORWARD));
}

UTEST(slst_wide, a_run_takes_out_and_puts_in_ids_next_to_each_other) {
  static const uint16_t from[] = { 1, 2, 3, 4, 5 };
  static const uint16_t to[] = { 1, 7, 8, 9, 5 };
  static const uint16_t runs[] = { 1, 1, 3, 2, 3, 4, 1, 1, 3, 7, 8, 9 }; /* 2 3 4 out from place 1; 7 8 9 in at 1 */
  uint16_t out[8];

  ASSERT_EQ(5, SlstWideApply(runs, 12, from, 5, out, 8, SLST_WIDE_FORWARD));
  ASSERT_EQ(0, memcmp(to, out, sizeof(to)));
  ASSERT_EQ(5, SlstWideApply(runs, 12, to, 5, out, 8, SLST_WIDE_BACK));
  ASSERT_EQ(0, memcmp(from, out, sizeof(from)));
}

UTEST(slst_wide, a_run_of_one_id_is_its_place_flagged_and_the_id) {
  static const uint16_t from[] = { 1, 2, 3 };
  static const uint16_t to[] = { 1, 9, 3 };
  uint16_t runs[] = { 1, SLST_WIDE_SINGLE | 1, 2, 1, SLST_WIDE_SINGLE | 1, 9 }; /* 2 out from place 1, 9 in at 1 */
  uint16_t out[4];

  ASSERT_EQ(3, SlstWideApply(runs, 6, from, 3, out, 4, SLST_WIDE_FORWARD));
  ASSERT_EQ(0, memcmp(to, out, sizeof(to)));
  ASSERT_EQ(3, SlstWideApply(runs, 6, to, 3, out, 4, SLST_WIDE_BACK));
  ASSERT_EQ(0, memcmp(from, out, sizeof(from)));
}

/* ids 0 to SLST_WIDE_LONG_PREFIX - 1, then tail: a list of the shared long case */
static int LongList(const uint16_t *tail, int tail_length, uint16_t *list) {
  int i;

  for (i=0;i<SLST_WIDE_LONG_PREFIX;i++)
    list[i] = (uint16_t)i;
  memcpy(&list[SLST_WIDE_LONG_PREFIX], tail, tail_length*sizeof(uint16_t));
  return SLST_WIDE_LONG_PREFIX + tail_length;
}

UTEST(slst_wide, the_builds_short_change_takes_its_list_to_the_next) {
  uint16_t out[16];

  ASSERT_EQ(LENGTH(short_after), SlstWideApply(short_change, LENGTH(short_change), short_before, LENGTH(short_before),
    out, 16, SLST_WIDE_FORWARD));
  ASSERT_EQ(0, memcmp(short_after, out, sizeof(short_after)));
}

UTEST(slst_wide, the_builds_short_change_takes_the_next_list_back) {
  uint16_t out[16];

  ASSERT_EQ(LENGTH(short_before), SlstWideApply(short_change, LENGTH(short_change), short_after, LENGTH(short_after),
    out, 16, SLST_WIDE_BACK));
  ASSERT_EQ(0, memcmp(short_before, out, sizeof(short_before)));
}

UTEST(slst_wide, the_builds_change_past_4095_takes_its_list_to_the_next) {
  static uint16_t before[4600], after[4600], out[4600];
  int before_length, after_length;

  before_length = LongList(long_before, LENGTH(long_before), before);
  after_length = LongList(long_after, LENGTH(long_after), after);
  ASSERT_EQ(after_length, SlstWideApply(long_change, LENGTH(long_change), before, before_length, out, 4600,
    SLST_WIDE_FORWARD));
  ASSERT_EQ(0, memcmp(after, out, after_length*sizeof(uint16_t)));
}

UTEST(slst_wide, the_builds_change_past_4095_takes_the_next_list_back) {
  static uint16_t before[4600], after[4600], out[4600];
  int before_length, after_length;

  before_length = LongList(long_before, LENGTH(long_before), before);
  after_length = LongList(long_after, LENGTH(long_after), after);
  ASSERT_EQ(before_length, SlstWideApply(long_change, LENGTH(long_change), after, after_length, out, 4600,
    SLST_WIDE_BACK));
  ASSERT_EQ(0, memcmp(before, out, before_length*sizeof(uint16_t)));
}
