#ifndef _PC_TRIAL_TIMER_H_
#define _PC_TRIAL_TIMER_H_

#include "common.h"

/* a time trial's timer (pc). it counts the game clock's ticks (pc/time.h), as movement does */
typedef struct {
  int started;
  uint32_t ticks;
} trial_timer;

extern void TrialTimerReset(trial_timer *timer);
extern void TrialTimerStart(trial_timer *timer);
extern void TrialTimerAdd(trial_timer *timer, uint32_t frame_ticks, int game_running);

#define TRIAL_TIMER_TEXT_MAX 9 /* 99:59.99, with its ending 0 */

extern void TrialTimerText(char *text, size_t size, uint32_t ticks);

#define TRIAL_TIMER_PUNCTUATION_PERCENT 40 /* of a digit's width */

extern int32_t TrialTimerCharWidth(char c, int32_t digit_width);

#endif /* _PC_TRIAL_TIMER_H_ */
