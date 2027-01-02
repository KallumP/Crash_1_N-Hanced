#include "trial_timer.h"
#include "gool.h"
#include "pc/pace.h"

#define SECONDS_MOST (100 * 60) /* the time's text has room for two digits of minutes */

void TrialTimerReset(trial_timer *timer, uint32_t lid) {
  *timer = { lid, 0, 0 };
}

void TrialTimerStep(trial_timer *timer, uint32_t lid, int touching_clock, int running) {
  if (!running || lid != timer->lid) { return; }
  if (timer->started) { timer->frames++; }
  else if (touching_clock) { timer->started = 1; }
}

int TrialTimerIsShown(const trial_timer *timer, uint32_t lid, uint32_t display_flags) {
  return timer->started && lid == timer->lid && (display_flags & GOOL_FLAG_DISPLAY) != 0;
}

void TrialTimerText(char *text, size_t size, uint32_t frames) {
  const int64_t longest = SECONDS_MOST * 100 - 1;
  int64_t hundredths;
  int seconds;

  hundredths = frames * NTSC_SECONDS * 100 / NTSC_FRAMES;
  hundredths = min(hundredths, longest);
  seconds = static_cast<int>(hundredths / 100);
  snprintf(text, size, "%d:%02d.%02d", seconds / 60, seconds % 60, static_cast<int>(hundredths % 100));
}

int32_t TrialTimerCharWidth(char c, int32_t digit_width) {
  if (c >= '0' && c <= '9') { return digit_width; }
  return digit_width * TRIAL_TIMER_PUNCTUATION_PERCENT / 100;
}

int TrialTimerIsDigit(char c) {
  return c >= '0' && c <= '9';
}

trial_timer_place TrialTimerPlaceOf(const char *text, int idx, int32_t digit_width) {
  return { 0, 0 };
}
