#ifndef _PC_TIME_TRIAL_GAME_H_
#define _PC_TIME_TRIAL_GAME_H_

#include "gool.h"

/* time trials in the game (pc). see time_trial.h */
extern void TimeTrialLevelStarts(const gool_object *player);
extern void TimeTrialUpdate(int running);
extern void TimeTrialDraw(int32_t alpha);
extern int TimeTrialHidesEntity(const zone_entity *entity);
extern void TimeTrialChangeDrop(int type, int argc, uint32_t *args);

#endif /* _PC_TIME_TRIAL_GAME_H_ */
