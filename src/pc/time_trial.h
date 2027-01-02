#ifndef _PC_TIME_TRIAL_H_
#define _PC_TIME_TRIAL_H_

#include "common.h"
#include "geom.h"
#include "formats/zdat.h"
#include "pc/levelahead.h"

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

/*
 * a level's own place for its clock, in half crates from where crash lands: right of him (left is negative), away from
 * the camera (nearer is negative), and up from where it'd hang over the floor there, or at his height with no floor
 */
typedef struct {
  uint32_t lid;
  int right, away, up;
} time_trial_place;

extern const time_trial_place *TimeTrialPlaceIn(uint32_t lid);
extern vec TimeTrialSpotAtPlace(const time_trial_place *place, const vec *landing, time_trial_floor floor_at);
extern vec TimeTrialWayAhead(const zone_path_point *camera_path, int length, int from);
extern vec TimeTrialClockSpot(uint32_t lid, const vec *start, const vec *way, time_trial_floor floor_at);

/* a clock put in a level. it's kept through a bonus round, which crash comes back from without starting the level again */
typedef struct {
  uint32_t lid;
  eid_t zone;
  vec spot;
} time_trial_clock;

extern int TimeTrialClockIsShown(const time_trial_clock *clock, uint32_t lid, uint32_t display_flags,
  const level_ahead_list *zones_with_objects);

#define TIME_TRIAL_CLOCK_TURN 64 /* a frame, in 12 bit angles: round in about 2 seconds */

extern int32_t TimeTrialClockTurn(int32_t turn, int running);

#endif /* _PC_TIME_TRIAL_H_ */
