#ifndef _PC_TIME_TRIAL_H_
#define _PC_TIME_TRIAL_H_

#include "common.h"

/* time trials (pc): with the time_trials setting on, a clock stands just ahead of where crash starts a level */

/* what decides whether the clock is there, besides the level */
typedef struct {
  int setting_on;
  int two_players;
  int playing_demo;
} time_trial_mode;

extern int LevelHasTimeTrial(uint32_t lid);
extern int TimeTrialHasClock(const time_trial_mode *mode, uint32_t lid);

#endif /* _PC_TIME_TRIAL_H_ */
