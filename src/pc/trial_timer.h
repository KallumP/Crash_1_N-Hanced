#ifndef _PC_TRIAL_TIMER_H_
#define _PC_TRIAL_TIMER_H_

#include "common.h"

/* a time trial's timer (pc). it counts game frames, which last the same on every run and in a replay */
typedef struct {
  uint32_t lid; /* the level its clock stands in */
  int started;
  uint32_t ticks;
  uint32_t frames;
} trial_timer;

extern void TrialTimerReset(trial_timer *timer, uint32_t lid);
extern void TrialTimerStart(trial_timer *timer);
extern void TrialTimerAdd(trial_timer *timer, uint32_t frame_ticks, int game_running);
extern void TrialTimerStep(trial_timer *timer, uint32_t lid, int touching_clock, int running);
extern int TrialTimerIsShown(const trial_timer *timer, uint32_t lid, uint32_t display_flags);

#define TRIAL_TIMER_TEXT_MAX 9 /* 99:59.99, with its ending 0 */

extern void TrialTimerText(char *text, size_t size, uint32_t frames);

#define TRIAL_TIMER_PUNCTUATION_PERCENT 40 /* of a digit's width */

extern int32_t TrialTimerCharWidth(char c, int32_t digit_width);

#endif /* _PC_TRIAL_TIMER_H_ */
