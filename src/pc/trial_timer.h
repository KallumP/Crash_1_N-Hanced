#ifndef _PC_TRIAL_TIMER_H_
#define _PC_TRIAL_TIMER_H_

#include "common.h"

/* a time trial's timer (pc). it counts game frames, which last the same on every run and in a replay */
typedef struct {
  uint32_t lid; /* the level its clock stands in */
  int started;
  uint32_t frames;
} trial_timer;

extern void TrialTimerReset(trial_timer *timer, uint32_t lid);
extern void TrialTimerStep(trial_timer *timer, uint32_t lid, int touching_clock, int running);
extern int TrialTimerIsShown(const trial_timer *timer, uint32_t lid, uint32_t display_flags);

#define TRIAL_TIMER_TEXT_MAX 9 /* 99:59.99, with its ending 0 */

extern void TrialTimerText(char *text, size_t size, uint32_t frames);

#define TRIAL_TIMER_PUNCTUATION_PERCENT 40 /* of a digit's width */

extern int32_t TrialTimerCharWidth(char c, int32_t digit_width);

/* where a character's picture goes, from the text's left edge, in the font's units */
typedef struct {
  int32_t x, width;
} trial_timer_place;

extern int TrialTimerIsDigit(char c);
extern trial_timer_place TrialTimerPlaceOf(const char *text, int idx, int32_t digit_width);

#endif /* _PC_TRIAL_TIMER_H_ */
