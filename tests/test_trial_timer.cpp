#include "utest.h"
#include "pc/time.h"
#include "pc/trial_timer.h"

#define PAUSED  0
#define RUNNING 1
#define FRAME   34 /* ticks */

UTEST(trial_timer, a_started_timer_adds_each_frames_ticks) {
  trial_timer timer = { 0, 0 };

  TrialTimerStart(&timer);
  TrialTimerAdd(&timer, FRAME, RUNNING);
  TrialTimerAdd(&timer, 2*FRAME, RUNNING);
  ASSERT_EQ((uint32_t)(3*FRAME), timer.ticks);
}

UTEST(trial_timer, it_starts_from_zero) {
  trial_timer timer = { 0, 500 };

  TrialTimerStart(&timer);
  ASSERT_EQ(0u, timer.ticks);
}

UTEST(trial_timer, it_holds_while_the_game_is_paused) {
  trial_timer timer = { 1, 500 };

  TrialTimerAdd(&timer, FRAME, PAUSED);
  ASSERT_EQ(500u, timer.ticks);
}

UTEST(trial_timer, it_holds_at_zero_until_its_started) {
  trial_timer timer = { 0, 0 };

  TrialTimerAdd(&timer, FRAME, RUNNING);
  ASSERT_EQ(0u, timer.ticks);
}

UTEST(trial_timer, a_reset_timer_isnt_started) {
  trial_timer timer = { 1, 500 };

  TrialTimerReset(&timer);
  ASSERT_FALSE(timer.started);
}

/* a hundredth's first tick */
static uint32_t TicksAt(int64_t hundredths) {
  const int64_t cycles_a_hundredth = PS1_CPU_HZ / 100;

  return (uint32_t)((hundredths * cycles_a_hundredth + TICK_CYCLES - 1) / TICK_CYCLES);
}

#define HUNDREDTHS(minutes, seconds, hundredths) (((minutes)*60 + (seconds))*100 + (hundredths))

static const char *TextAt(int64_t hundredths) {
  static char text[TRIAL_TIMER_TEXT_MAX];

  TrialTimerText(text, sizeof(text), TicksAt(hundredths));
  return text;
}

UTEST(trial_timer, no_time_is_all_zeros) {
  ASSERT_STREQ("0:00.00", TextAt(0));
}

UTEST(trial_timer, a_time_is_minutes_seconds_hundredths) {
  ASSERT_STREQ("1:23.45", TextAt(HUNDREDTHS(1, 23, 45)));
}

UTEST(trial_timer, seconds_have_two_digits) {
  ASSERT_STREQ("0:05.00", TextAt(HUNDREDTHS(0, 5, 0)));
}

UTEST(trial_timer, a_tick_short_of_a_minute_is_still_seconds) {
  char text[TRIAL_TIMER_TEXT_MAX];

  TrialTimerText(text, sizeof(text), TicksAt(HUNDREDTHS(1, 0, 0)) - 1);
  ASSERT_STREQ("0:59.99", text);
}

UTEST(trial_timer, sixty_seconds_are_a_minute) {
  ASSERT_STREQ("1:00.00", TextAt(HUNDREDTHS(1, 0, 0)));
}

UTEST(trial_timer, the_longest_time_is_just_short_of_100_minutes) {
  ASSERT_STREQ("99:59.99", TextAt(HUNDREDTHS(99, 59, 99)));
}

UTEST(trial_timer, a_longer_time_stays_at_the_longest) {
  ASSERT_STREQ("99:59.99", TextAt(HUNDREDTHS(100, 0, 0)));
}

UTEST(trial_timer, the_most_ticks_there_can_be_stay_at_the_longest_time) {
  char text[TRIAL_TIMER_TEXT_MAX];

  TrialTimerText(text, sizeof(text), UINT32_MAX);
  ASSERT_STREQ("99:59.99", text);
}

UTEST(trial_timer, a_digit_takes_a_digits_width) {
  ASSERT_EQ(300, TrialTimerCharWidth('0', 300));
  ASSERT_EQ(300, TrialTimerCharWidth('9', 300));
}

UTEST(trial_timer, a_colon_is_narrower) {
  ASSERT_EQ(300 * TRIAL_TIMER_PUNCTUATION_PERCENT / 100, TrialTimerCharWidth(':', 300));
}

UTEST(trial_timer, a_point_is_narrower) {
  ASSERT_EQ(300 * TRIAL_TIMER_PUNCTUATION_PERCENT / 100, TrialTimerCharWidth('.', 300));
}
