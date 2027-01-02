#include "utest.h"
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
