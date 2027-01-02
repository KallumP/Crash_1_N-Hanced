#include "trial_timer.h"
#include "gool.h"
#include "pc/boxhud.h"
#include "pc/hud_characters.h"
#include "pc/pace.h"

#define SECONDS_MOST (100 * 60) /* the time's text has room for two digits of minutes */
#define PUNCTUATION_ROOM_PERCENT 40 /* of a digit's */

void TrialTimerReset(trial_timer *timer, uint32_t lid) {
  *timer = { lid, 0, 0 };
}

void TrialTimerStep(trial_timer *timer, uint32_t lid, int touching_clock, int running) {
  if (!running || lid != timer->lid) { return; }
  if (timer->started) { timer->frames++; }
  else if (touching_clock) { timer->started = 1; }
}

int TrialTimerIsOn(const trial_timer *timer, uint32_t lid) {
  return timer->started && lid == timer->lid;
}

int TrialTimerIsShown(const trial_timer *timer, uint32_t lid, uint32_t display_flags) {
  return TrialTimerIsOn(timer, lid) && (display_flags & GOOL_FLAG_DISPLAY) != 0;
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

int TrialTimerIsDigit(char c) {
  return c >= '0' && c <= '9';
}

static int32_t RoomFor(char c, int32_t digit_width) {
  if (TrialTimerIsDigit(c)) { return digit_width; }
  return digit_width * PUNCTUATION_ROOM_PERCENT / 100;
}

trial_timer_place TrialTimerPlaceOf(const char *text, int idx, int32_t digit_width) {
  trial_timer_place place = { 0, FONT_CHAR_SIZE };

  for (int i = 0; i < idx; i++) { place.x += RoomFor(text[i], digit_width); }
  if (!TrialTimerIsDigit(text[idx])) {
    place.width = FONT_CHAR_SIZE * DOTS_WIDTH_PERCENT / 100;
    place.x += (RoomFor(text[idx], digit_width) - place.width) / 2;
  }
  return place;
}
