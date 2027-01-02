#include "time_trial.h"
#include "pc/boxtotals.h"

/* a level with a box gem is one that's run from start to end: not a boss, a bonus round or the great hall */
int LevelHasTimeTrial(uint32_t lid) {
  return lid == LID_TEST || GameLevelBoxTotal(lid) > 0;
}

int TimeTrialHasClock(const time_trial_mode *mode, uint32_t lid) {
  return mode->setting_on && !mode->two_players && !mode->playing_demo && LevelHasTimeTrial(lid);
}

vec TimeTrialWayAhead(const zone_path_point *camera_path, int length, int from) {
  return { 0, 0, 0 };
}

vec TimeTrialClockSpot(uint32_t lid, const vec *start, const vec *way, time_trial_floor floor_at) {
  return { 0, 0, 0 };
}
