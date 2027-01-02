#include "utest.h"
#include "gool.h"
#include "ns.h"
#include "pc/boxhud.h"
#include "pc/hud_characters.h"
#include "pc/trial_timer.h"

#define PAUSED       0
#define RUNNING      1
#define TOUCHING     1
#define NOT_TOUCHING 0
#define SOME_FRAMES  500

static trial_timer StartedTimer() { return { LID_NSANITYBEACH, 1, SOME_FRAMES }; }

static trial_timer WaitingTimer() { return { LID_NSANITYBEACH, 0, 0 }; }

UTEST(trial_timer, touching_the_clock_starts_it) {
  trial_timer timer = WaitingTimer();

  TrialTimerStep(&timer, LID_NSANITYBEACH, TOUCHING, RUNNING);
  ASSERT_TRUE(timer.started);
}

UTEST(trial_timer, the_frame_that_touches_the_clock_isnt_counted) {
  trial_timer timer = WaitingTimer();

  TrialTimerStep(&timer, LID_NSANITYBEACH, TOUCHING, RUNNING);
  ASSERT_EQ(0u, timer.frames);
}

UTEST(trial_timer, it_waits_until_the_clock_is_touched) {
  trial_timer timer = WaitingTimer();

  TrialTimerStep(&timer, LID_NSANITYBEACH, NOT_TOUCHING, RUNNING);
  ASSERT_FALSE(timer.started);
}

UTEST(trial_timer, a_waiting_timer_counts_nothing) {
  trial_timer timer = WaitingTimer();

  TrialTimerStep(&timer, LID_NSANITYBEACH, NOT_TOUCHING, RUNNING);
  ASSERT_EQ(0u, timer.frames);
}

UTEST(trial_timer, a_started_timer_counts_each_frame) {
  trial_timer timer = StartedTimer();

  TrialTimerStep(&timer, LID_NSANITYBEACH, NOT_TOUCHING, RUNNING);
  TrialTimerStep(&timer, LID_NSANITYBEACH, NOT_TOUCHING, RUNNING);
  ASSERT_EQ(SOME_FRAMES + 2u, timer.frames);
}

UTEST(trial_timer, it_holds_while_the_game_is_paused) {
  trial_timer timer = StartedTimer();

  TrialTimerStep(&timer, LID_NSANITYBEACH, NOT_TOUCHING, PAUSED);
  ASSERT_EQ((uint32_t)SOME_FRAMES, timer.frames);
}

UTEST(trial_timer, it_holds_in_another_level) {
  trial_timer timer = StartedTimer();

  TrialTimerStep(&timer, LID_BONUS, NOT_TOUCHING, RUNNING);
  ASSERT_EQ((uint32_t)SOME_FRAMES, timer.frames);
}

UTEST(trial_timer, a_reset_timer_isnt_started) {
  trial_timer timer = StartedTimer();

  TrialTimerReset(&timer, LID_NSANITYBEACH);
  ASSERT_FALSE(timer.started);
}

UTEST(trial_timer, a_reset_timer_is_at_zero) {
  trial_timer timer = StartedTimer();

  TrialTimerReset(&timer, LID_NSANITYBEACH);
  ASSERT_EQ(0u, timer.frames);
}

UTEST(trial_timer, a_reset_timer_is_for_the_level_it_is_given) {
  trial_timer timer = StartedTimer();

  TrialTimerReset(&timer, LID_JUNGLEROLLERS);
  ASSERT_EQ((uint32_t)LID_JUNGLEROLLERS, timer.lid);
}

UTEST(trial_timer, a_started_timer_is_shown) {
  trial_timer timer = StartedTimer();

  ASSERT_TRUE(TrialTimerIsShown(&timer, LID_NSANITYBEACH, GOOL_FLAG_DISPLAY));
}

UTEST(trial_timer, a_waiting_timer_is_hidden) {
  trial_timer timer = WaitingTimer();

  ASSERT_FALSE(TrialTimerIsShown(&timer, LID_NSANITYBEACH, GOOL_FLAG_DISPLAY));
}

UTEST(trial_timer, it_is_hidden_in_another_level) {
  trial_timer timer = StartedTimer();

  ASSERT_FALSE(TrialTimerIsShown(&timer, LID_BONUS, GOOL_FLAG_DISPLAY));
}

UTEST(trial_timer, it_is_hidden_while_all_objects_are) {
  trial_timer timer = StartedTimer();

  ASSERT_FALSE(TrialTimerIsShown(&timer, LID_NSANITYBEACH, 0));
}

/* the game runs at 29.97 frames a second: 30000 in 1001 seconds */
static const char *TextAfter(uint32_t frames) {
  static char text[TRIAL_TIMER_TEXT_MAX];

  TrialTimerText(text, sizeof(text), frames);
  return text;
}

UTEST(trial_timer, no_time_is_all_zeros) {
  ASSERT_STREQ("0:00.00", TextAfter(0));
}

UTEST(trial_timer, a_frame_is_three_hundredths) {
  ASSERT_STREQ("0:00.03", TextAfter(1));
}

UTEST(trial_timer, thirty_thousand_frames_are_1001_seconds) {
  ASSERT_STREQ("16:41.00", TextAfter(30000));
}

UTEST(trial_timer, a_time_is_minutes_seconds_hundredths) {
  ASSERT_STREQ("1:23.48", TextAfter(2502));
}

UTEST(trial_timer, seconds_have_two_digits) {
  ASSERT_STREQ("0:05.00", TextAfter(150));
}

UTEST(trial_timer, the_last_frame_of_a_minute_is_59_seconds) {
  ASSERT_STREQ("0:59.99", TextAfter(1798));
}

UTEST(trial_timer, the_next_frame_is_a_minute) {
  ASSERT_STREQ("1:00.02", TextAfter(1799));
}

#define LAST_FRAME_UNDER_100_MINUTES 179820

UTEST(trial_timer, the_longest_time_is_just_short_of_100_minutes) {
  ASSERT_STREQ("99:59.99", TextAfter(LAST_FRAME_UNDER_100_MINUTES));
}

UTEST(trial_timer, a_longer_time_stays_at_the_longest) {
  ASSERT_STREQ("99:59.99", TextAfter(LAST_FRAME_UNDER_100_MINUTES + 1));
}

UTEST(trial_timer, the_most_frames_there_can_be_stay_at_the_longest_time) {
  ASSERT_STREQ("99:59.99", TextAfter(UINT32_MAX));
}

UTEST(trial_timer, the_text_is_cut_to_a_smaller_buffer) {
  char text[] = "xxxxxxxx";

  TrialTimerText(text, 5, 1798);
  ASSERT_STREQ("0:59", text);
  ASSERT_EQ('x', text[5]);
}

#define DIGIT_WIDTH 300

static int32_t LeftOf(const char *text, int idx) { return TrialTimerPlaceOf(text, idx, DIGIT_WIDTH).x; }

static int32_t WidthOf(const char *text, int idx) { return TrialTimerPlaceOf(text, idx, DIGIT_WIDTH).width; }

/* how far on the digit after c starts, with c between two digits */
static int32_t RoomFor(char c) {
  const char text[] = { '0', c, '0', 0 };

  return LeftOf(text, 2) - DIGIT_WIDTH;
}

UTEST(trial_timer, the_first_digit_is_at_the_left_edge) {
  ASSERT_EQ(0, LeftOf("1:23.45", 0));
}

UTEST(trial_timer, every_digit_takes_the_same_room) {
  for (char digit = '0'; digit <= '9'; digit++) { ASSERT_EQ(DIGIT_WIDTH, RoomFor(digit)); }
}

UTEST(trial_timer, a_digits_picture_is_a_font_characters_size) {
  ASSERT_EQ(FONT_CHAR_SIZE, WidthOf("1:23.45", 0));
}

UTEST(trial_timer, a_colon_takes_less_room_than_a_digit) {
  ASSERT_LT(RoomFor(':'), DIGIT_WIDTH);
}

UTEST(trial_timer, a_point_takes_less_room_than_a_digit) {
  ASSERT_LT(RoomFor('.'), DIGIT_WIDTH);
}

UTEST(trial_timer, a_colons_picture_keeps_its_shape) {
  ASSERT_EQ(FONT_CHAR_SIZE * DOTS_WIDTH_PERCENT / 100, WidthOf("1:23.45", 1));
}

UTEST(trial_timer, a_colons_picture_fits_its_room) {
  ASSERT_LE(WidthOf("1:23.45", 1), RoomFor(':'));
}

UTEST(trial_timer, a_colon_is_as_far_from_the_digit_on_each_side) {
  const char *text = "1:23.45";
  int32_t gap_before, gap_after;

  gap_before = LeftOf(text, 1) - DIGIT_WIDTH;
  gap_after = LeftOf(text, 2) - (LeftOf(text, 1) + WidthOf(text, 1));
  ASSERT_EQ(gap_before, gap_after);
}
