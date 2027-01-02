#include "trial_timer.h"
#include "pc/time.h"

#define HUNDREDTHS_A_SECOND 100
#define HUNDREDTHS_A_MINUTE (60 * HUNDREDTHS_A_SECOND)
#define HUNDREDTHS_MOST     (100 * HUNDREDTHS_A_MINUTE - 1)

void TrialTimerReset(trial_timer *timer, uint32_t lid) {
  timer->started = 0;
  timer->ticks = 0;
}

void TrialTimerStart(trial_timer *timer) {
  timer->started = 1;
  timer->ticks = 0;
}

void TrialTimerAdd(trial_timer *timer, uint32_t frame_ticks, int game_running) {
  if (!timer->started || !game_running) { return; }
  timer->ticks += frame_ticks;
}

void TrialTimerStep(trial_timer *timer, uint32_t lid, int touching_clock, int running) {
}

int TrialTimerIsShown(const trial_timer *timer, uint32_t lid, uint32_t display_flags) {
  return 0;
}

void TrialTimerText(char *text, size_t size, uint32_t ticks) {
  int hundredths;

  hundredths = (int)min((int64_t)ticks * TICK_CYCLES * HUNDREDTHS_A_SECOND / PS1_CPU_HZ, (int64_t)HUNDREDTHS_MOST);
  snprintf(text, size, "%d:%02d.%02d", hundredths / HUNDREDTHS_A_MINUTE,
    hundredths % HUNDREDTHS_A_MINUTE / HUNDREDTHS_A_SECOND, hundredths % HUNDREDTHS_A_SECOND);
}

int32_t TrialTimerCharWidth(char c, int32_t digit_width) {
  if (c >= '0' && c <= '9') { return digit_width; }
  return digit_width * TRIAL_TIMER_PUNCTUATION_PERCENT / 100;
}
