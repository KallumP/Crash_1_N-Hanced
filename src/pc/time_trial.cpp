#include <cmath>
#include "time_trial.h"
#include "gool.h"
#include "pc/boxtotals.h"

#define WAY_AHEAD_STEPS 8 /* points along the camera's path, past a wobble at its start */
#define HALF_A_CRATE       (TIME_TRIAL_CRATE/2)
#define AHEAD_MOST         8 /* half crates: far enough to be seen past crash */
#define AHEAD_LEAST        3
#define DROP_TO_FLOOR_MOST 64 /* half crates crash can fall as a level starts */

/* picked by playing each level; one that isn't here, as a custom level, has its clock the way the level goes */
static const time_trial_place clock_places[] = {
  { LID_CORTEXPOWER,        -4,   9 },
  { LID_HEAVYMACHINERY,      0,   0, 4 },
  { LID_NSANITYBEACH,        6,   2 },
  { LID_JUNGLEROLLERS,      -4,   0 },
  { LID_BOULDERS,            3,  -5 },
  { LID_UPSTREAM,           -3,  10, 3 },
  { LID_HOGWILD,             4,  10 },
  { LID_WHOLEHOG,            4,  10 },
  { LID_THEGREATGATE,        6,   0 },
  { LID_NATIVEFORTRESS,      6,   0 },
  { LID_UPTHECREEK,          0,  -3 },
  { LID_THELOSTCITY,        -5,  -2, 5 },
  { LID_TEMPLERUINS,         0,   8, 4 },
  { LID_ROADTONOWHERE,      -3,  -4, -1 },
  { LID_BOULDERDASH,         4,   0 },
  { LID_SUNSETVISTA,        -8,   0 },
  { LID_GENERATORROOM,       4,  11, 5 },
  { LID_TOXICWASTE,          0,   0, 4 },
  { LID_THEHIGHROAD,        -3,  -2, 4 },
  { LID_SLIPPERYCLIMB,       8,   0 },
  { LID_LIGHTSOUT,          -5,   5, 2 },
  { LID_FUMBLINGINTHEDARK,  -5,  14, 1 },
  { LID_JAWSOFDARKNESS,      0,  -3 },
  { LID_CASTLEMACHINERY,    14,   0 },
  { LID_THELAB,             -4,   6 },
  { LID_STORMYASCENT,      -13,   0 },
};

/* a level with a box gem is one that's run from start to end: not a boss, a bonus round or the great hall */
int LevelHasTimeTrial(uint32_t lid) {
  return lid == LID_TEST || GameLevelBoxTotal(lid) > 0;
}

int TimeTrialHasClock(const time_trial_mode *mode, uint32_t lid) {
  return mode->setting_on && !mode->two_players && !mode->playing_demo && LevelHasTimeTrial(lid);
}

/* which way the level goes over the ground from a point on its camera's path; 0 if the path goes nowhere */
vec TimeTrialWayAhead(const zone_path_point *camera_path, int length, int from) {
  const zone_path_point *here, *ahead;

  here = &camera_path[max(min(from, length - 1 - WAY_AHEAD_STEPS), 0)];
  ahead = &camera_path[min(from + WAY_AHEAD_STEPS, length - 1)];
  return { ahead->x - here->x, 0, ahead->z - here->z };
}

static vec Ahead(const vec *from, const vec *way, int half_crates) {
  double length;
  vec place;

  place = *from;
  length = std::hypot(way->x, way->z);
  if (length == 0) { return place; }
  place.x += (int32_t)std::lround(way->x / length * half_crates * HALF_A_CRATE);
  place.z += (int32_t)std::lround(way->z / length * half_crates * HALF_A_CRATE);
  return place;
}

/* where crash stands once he's landed: some levels start him in the air */
static vec Landing(const vec *start, time_trial_floor floor_at) {
  vec place;
  int half_crates;

  for (half_crates=0;half_crates<=DROP_TO_FLOOR_MOST;half_crates++) {
    place = *start;
    place.y -= half_crates * HALF_A_CRATE;
    if (floor_at(&place, &place.y)) { return place; }
  }
  return *start;
}

const time_trial_place *TimeTrialPlaceIn(uint32_t lid) {
  for (const time_trial_place &place : clock_places) {
    if (place.lid == lid) { return &place; }
  }
  return 0;
}

vec TimeTrialSpotAtPlace(const time_trial_place *place, const vec *landing, time_trial_floor floor_at) {
  vec spot;

  spot = *landing;
  spot.x += place->right * HALF_A_CRATE;
  spot.z -= place->away * HALF_A_CRATE;
  floor_at(&spot, &spot.y);
  spot.y += place->up * HALF_A_CRATE + TIME_TRIAL_CLOCK_HEIGHT;
  return spot;
}

/* as far the way the level goes as the floor carries on */
static vec SpotAhead(const vec *landing, const vec *way, time_trial_floor floor_at) {
  vec place;
  int half_crates;

  for (half_crates=AHEAD_MOST;half_crates>=AHEAD_LEAST;half_crates--) {
    place = Ahead(landing, way, half_crates);
    if (floor_at(&place, &place.y)) { break; }
  }
  place.y += TIME_TRIAL_CLOCK_HEIGHT;
  return place;
}

/* near where crash starts a level */
vec TimeTrialClockSpot(uint32_t lid, const vec *start, const vec *way, time_trial_floor floor_at) {
  const time_trial_place *own_place;
  vec landing;

  landing = Landing(start, floor_at);
  own_place = TimeTrialPlaceIn(lid);
  if (own_place) { return TimeTrialSpotAtPlace(own_place, &landing, floor_at); }
  return SpotAhead(&landing, way, floor_at);
}


int TimeTrialClockIsShown(const time_trial_clock *clock, uint32_t lid, uint32_t display_flags,
  const level_ahead_list *zones_with_objects) {
  const uint32_t objects_shown = GOOL_FLAG_DISPLAY | GOOL_FLAG_DISPLAY_C4;

  return clock->lid == lid
    && (display_flags & objects_shown) == objects_shown
    && LevelAheadIsListed(zones_with_objects, clock->zone);
}

int32_t TimeTrialClockTurn(int32_t turn, int running) {
  if (!running) { return turn; }
  return angle12(turn + TIME_TRIAL_CLOCK_TURN);
}
