#include "trial_timer.h"

void TrialTimerReset(trial_timer *timer) {
}

void TrialTimerStart(trial_timer *timer) {
}

void TrialTimerAdd(trial_timer *timer, uint32_t frame_ticks, int game_running) {
  timer->ticks = 1;
}
