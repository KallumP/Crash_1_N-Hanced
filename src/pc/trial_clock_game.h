#ifndef _PC_TRIAL_CLOCK_GAME_H_
#define _PC_TRIAL_CLOCK_GAME_H_

#include "gool.h"

/* the time trial clock in the game (pc). see time_trial.h */
extern void TrialClockPlaceAtStart(const gool_object *player);
extern void TrialClockUpdate(int running);
extern void TrialClockDraw(int32_t alpha);

#endif /* _PC_TRIAL_CLOCK_GAME_H_ */
