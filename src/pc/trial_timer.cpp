#include "trial_timer.h"

void TrialTimerReset(trial_timer *timer) {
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

void TrialTimerText(char *text, size_t size, uint32_t ticks) {
  text[0] = 0;
}
