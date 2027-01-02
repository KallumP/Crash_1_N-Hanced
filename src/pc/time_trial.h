#ifndef _PC_TIME_TRIAL_H_
#define _PC_TIME_TRIAL_H_

#include "common.h"
#include "geom.h"
#include "formats/zdat.h"

/* time trials (pc): with the time_trials setting on, a clock stands just ahead of where crash starts a level */

/* what decides whether the clock is there, besides the level */
typedef struct {
  int setting_on;
  int two_players;
  int playing_demo;
} time_trial_mode;

extern int LevelHasTimeTrial(uint32_t lid);
extern int TimeTrialHasClock(const time_trial_mode *mode, uint32_t lid);

/* whether the level has floor at a place, or a step from it, and that floor's height */
typedef int (*time_trial_floor)(const vec *place, int32_t *floor_height);

#define TIME_TRIAL_CRATE        0x19000 /* a crate's width */
#define TIME_TRIAL_CLOCK_HEIGHT TIME_TRIAL_CRATE /* its middle's, over the floor */

extern vec TimeTrialWayAhead(const zone_path_point *camera_path, int length, int from);
extern vec TimeTrialClockSpot(uint32_t lid, const vec *start, const vec *way, time_trial_floor floor_at);

#endif /* _PC_TIME_TRIAL_H_ */
