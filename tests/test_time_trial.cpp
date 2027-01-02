#include <cstdlib>
#include <string>
#include "utest.h"
#include "gool.h"
#include "pc/time_trial.h"

static const uint32_t levels_with_a_time_trial[] = {
  LID_CORTEXPOWER, LID_GENERATORROOM, LID_HEAVYMACHINERY, LID_TOXICWASTE, LID_NSANITYBEACH,
  LID_JUNGLEROLLERS, LID_BOULDERS, LID_UPSTREAM, LID_HOGWILD, LID_THEGREATGATE, LID_BOULDERDASH,
  LID_ROADTONOWHERE, LID_ROLLINGSTONES, LID_THEHIGHROAD, LID_UPTHECREEK, LID_NATIVEFORTRESS, LID_TEMPLERUINS,
  LID_JAWSOFDARKNESS, LID_WHOLEHOG, LID_THELOSTCITY, LID_STORMYASCENT, LID_SUNSETVISTA, LID_LIGHTSOUT,
  LID_THELAB, LID_FUMBLINGINTHEDARK, LID_SLIPPERYCLIMB, LID_CASTLEMACHINERY,
};

static const uint32_t levels_without_one[] = {
  LID_PAPUPAPU, LID_RIPPERROO, LID_KOALAKONG, LID_PINSTRIPE, LID_DRNBRIO, LID_DRNEOCORTEX,
  LID_BONUS, LID_BONUSTAWNA1, LID_BONUSTAWNA2, LID_BONUSBRIO, LID_BONUSCORTEX,
  LID_THEGREATHALL, LID_TITLE, LID_LEVELEND, LID_INTRO, LID_GAMEWIN,
};

UTEST(time_trial, a_custom_level_has_a_time_trial) {
  ASSERT_TRUE(LevelRunsStartToEnd(LID_TEST));
}

UTEST(time_trial, every_level_run_from_start_to_end_has_a_time_trial) {
  for (uint32_t lid : levels_with_a_time_trial)
    EXPECT_TRUE_MSG(LevelRunsStartToEnd(lid), std::to_string(lid).c_str());
}

UTEST(time_trial, bosses_bonus_rounds_and_screens_have_none) {
  for (uint32_t lid : levels_without_one)
    EXPECT_FALSE_MSG(LevelRunsStartToEnd(lid), std::to_string(lid).c_str());
}

UTEST(time_trial, a_level_has_a_clock_with_the_setting_on) {
  time_trial_mode mode = { 1, 0, 0 };

  ASSERT_TRUE(TimeTrialClockGoesIn(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_level_has_no_clock_with_the_setting_off) {
  time_trial_mode mode = { 0, 0, 0 };

  ASSERT_FALSE(TimeTrialClockGoesIn(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_level_has_no_clock_in_co_op) {
  time_trial_mode mode = { 1, 1, 0 };

  ASSERT_FALSE(TimeTrialClockGoesIn(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_level_has_no_clock_in_the_demo) {
  time_trial_mode mode = { 1, 0, 1 };

  ASSERT_FALSE(TimeTrialClockGoesIn(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_boss_has_no_clock_with_the_setting_on) {
  time_trial_mode mode = { 1, 0, 0 };

  ASSERT_FALSE(TimeTrialClockGoesIn(&mode, LID_PAPUPAPU));
}

#define CRATE TIME_TRIAL_CRATE

static const vec start = { 10*CRATE, 20*CRATE, 30*CRATE };
static const vec away = { 0, 0, -50 }; /* from the camera, as most levels go */
static const vec nowhere = { 0, 0, 0 };

static zone_path_point PathPoint(int16_t x, int16_t z) {
  zone_path_point point = {};

  point.x = x;
  point.z = z;
  return point;
}

UTEST(time_trial, the_way_ahead_follows_the_cameras_path) {
  const zone_path_point path[] = { PathPoint(0, 0), PathPoint(0, -10), PathPoint(0, -20) };
  vec way = TimeTrialWayAhead(path, 3, 0);

  ASSERT_EQ(0, way.x);
  ASSERT_LT(way.z, 0);
}

UTEST(time_trial, the_way_ahead_is_from_where_the_camera_is_on_its_path) {
  zone_path_point path[20];
  int i;

  for (i=0;i<20;i++)
    path[i] = i < 10 ? PathPoint(0, -i) : PathPoint(i - 10, -10);
  vec way = TimeTrialWayAhead(path, 20, 10);

  ASSERT_GT(way.x, 0);
  ASSERT_EQ(0, way.z);
}

UTEST(time_trial, the_way_ahead_at_the_paths_end_is_the_way_it_got_there) {
  const zone_path_point path[] = { PathPoint(0, 0), PathPoint(10, 0), PathPoint(20, 0) };
  vec way = TimeTrialWayAhead(path, 3, 2);

  ASSERT_GT(way.x, 0);
}

/* a path that bends all the way along, so each stretch of it goes its own way */
static vec WayAlongABend(int from) {
  zone_path_point path[20];
  int i;

  for (i=0;i<20;i++)
    path[i] = PathPoint(i*i, 0);
  return TimeTrialWayAhead(path, 20, from);
}

UTEST(time_trial, the_way_ahead_is_over_the_next_eight_points) {
  ASSERT_EQ(8*8, WayAlongABend(0).x);
}

UTEST(time_trial, the_way_ahead_at_the_paths_last_point_is_over_its_last_eight) {
  ASSERT_EQ(19*19 - 11*11, WayAlongABend(19).x);
}

UTEST(time_trial, a_path_of_one_point_goes_nowhere) {
  const zone_path_point path[] = { PathPoint(5, 5) };
  vec way = TimeTrialWayAhead(path, 1, 0);

  ASSERT_EQ(0, way.x);
  ASSERT_EQ(0, way.z);
}

static int FloorAtStart(const vec *place, int32_t *floor_height) {
  *floor_height = start.y;
  return 1;
}

static int FloorTwoAndAHalfCratesOn(const vec *place, int32_t *floor_height) {
  *floor_height = start.y;
  return place->z >= start.z - 5*CRATE/2;
}

static int FloorOnlyUnderStart(const vec *place, int32_t *floor_height) {
  *floor_height = start.y;
  return place->z == start.z;
}

/* the game finds a floor only from near it */
#define FLOOR_REACH (CRATE/4)

static int32_t lone_floor_y;

static int LoneFloor(const vec *place, int32_t *floor_height) {
  if (abs(place->y - lone_floor_y) > FLOOR_REACH) { return 0; }
  *floor_height = lone_floor_y;
  return 1;
}

static int32_t ClockHeightWithFloorDown(int half_crates) {
  lone_floor_y = start.y - half_crates*CRATE/2;
  return TimeTrialClockSpot(LID_TEST, &start, &away, LoneFloor).y;
}

static int FloorRisingAhead(const vec *place, int32_t *floor_height) {
  *floor_height = place->z == start.z ? start.y : start.y + CRATE/2;
  return 1;
}

static int NoFloorAnywhere(const vec *place, int32_t *floor_height) {
  return 0;
}

UTEST(time_trial, the_clock_stands_four_crates_ahead) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &away, FloorAtStart);

  ASSERT_EQ(start.x, spot.x);
  ASSERT_EQ(start.z - 4*CRATE, spot.z);
}

UTEST(time_trial, the_clock_stands_to_the_side_in_a_level_that_goes_sideways) {
  const vec right = { 50, 0, 0 };
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &right, FloorAtStart);

  ASSERT_EQ(start.x + 4*CRATE, spot.x);
  ASSERT_EQ(start.z, spot.z);
}

UTEST(time_trial, the_clock_is_as_far_ahead_in_a_level_that_goes_diagonally) {
  const vec diagonal = { 30, 0, -40 };
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &diagonal, FloorAtStart);

  ASSERT_EQ(start.x + 4*CRATE*3/5, spot.x);
  ASSERT_EQ(start.z - 4*CRATE*4/5, spot.z);
}

UTEST(time_trial, the_clock_hangs_over_the_floor) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &away, FloorAtStart);

  ASSERT_EQ(start.y + TIME_TRIAL_CLOCK_HEIGHT, spot.y);
}

UTEST(time_trial, the_clock_stands_nearer_where_the_floor_ends) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &away, FloorTwoAndAHalfCratesOn);

  ASSERT_EQ(start.z - 5*CRATE/2, spot.z);
}

UTEST(time_trial, the_clock_stands_one_and_a_half_crates_ahead_with_no_floor_there) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &away, FloorOnlyUnderStart);

  ASSERT_EQ(start.z - 3*CRATE/2, spot.z);
}

UTEST(time_trial, the_clock_is_on_the_floor_crash_starts_on) {
  ASSERT_EQ(start.y + TIME_TRIAL_CLOCK_HEIGHT, ClockHeightWithFloorDown(0));
}

UTEST(time_trial, the_clock_is_on_the_floor_crash_drops_to) {
  ASSERT_EQ(start.y - 3*CRATE + TIME_TRIAL_CLOCK_HEIGHT, ClockHeightWithFloorDown(6));
}

UTEST(time_trial, the_clock_is_on_a_floor_as_far_down_as_crash_can_drop) {
  ASSERT_EQ(start.y - 32*CRATE + TIME_TRIAL_CLOCK_HEIGHT, ClockHeightWithFloorDown(64));
}

UTEST(time_trial, the_clock_is_at_crashs_height_with_the_floor_further_down_than_that) {
  ASSERT_EQ(start.y + TIME_TRIAL_CLOCK_HEIGHT, ClockHeightWithFloorDown(65));
}

static int FloorAtStartWithAnotherUnderIt(const vec *place, int32_t *floor_height) {
  *floor_height = place->y >= start.y - FLOOR_REACH ? start.y : start.y - 3*CRATE;
  return 1;
}

UTEST(time_trial, the_clock_is_on_the_first_floor_under_crash) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &away, FloorAtStartWithAnotherUnderIt);

  ASSERT_EQ(start.y + TIME_TRIAL_CLOCK_HEIGHT, spot.y);
}

UTEST(time_trial, the_clock_is_on_the_floor_ahead_where_it_rises) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &away, FloorRisingAhead);

  ASSERT_EQ(start.y + CRATE/2 + TIME_TRIAL_CLOCK_HEIGHT, spot.y);
}

UTEST(time_trial, the_clock_is_at_crashs_height_with_no_floor_found) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &away, NoFloorAnywhere);

  ASSERT_EQ(start.y + TIME_TRIAL_CLOCK_HEIGHT, spot.y);
}

UTEST(time_trial, the_clock_is_over_crash_where_the_level_goes_nowhere) {
  vec spot = TimeTrialClockSpot(LID_TEST, &start, &nowhere, FloorAtStart);

  ASSERT_EQ(start.x, spot.x);
  ASSERT_EQ(start.z, spot.z);
}

/* right, away and up, in half crates */
static vec SpotAt(int right, int away, int up, time_trial_floor floor_at) {
  const time_trial_place place = { LID_TEST, right, away, up };

  return TimeTrialSpotAtPlace(&place, &start, floor_at);
}

UTEST(time_trial, a_place_is_its_half_crates_to_the_right) {
  ASSERT_EQ(start.x + 3*CRATE/2, SpotAt(3, 0, 0, FloorAtStart).x);
}

UTEST(time_trial, a_place_is_its_half_crates_away_from_the_camera) {
  ASSERT_EQ(start.z - 3*CRATE/2, SpotAt(0, 3, 0, FloorAtStart).z);
}

UTEST(time_trial, a_places_height_is_added_over_the_floor) {
  ASSERT_EQ(start.y + 3*CRATE/2 + TIME_TRIAL_CLOCK_HEIGHT, SpotAt(0, 0, 3, FloorAtStart).y);
}

UTEST(time_trial, a_place_is_over_the_floor_there) {
  ASSERT_EQ(start.y + CRATE/2 + TIME_TRIAL_CLOCK_HEIGHT, SpotAt(0, 3, 0, FloorRisingAhead).y);
}

UTEST(time_trial, a_place_with_no_floor_is_over_the_height_crash_stands_at) {
  ASSERT_EQ(start.y + TIME_TRIAL_CLOCK_HEIGHT, SpotAt(0, 3, 0, FloorOnlyUnderStart).y);
}

UTEST(time_trial, a_level_with_its_own_place_has_its_clock_there) {
  vec own = TimeTrialSpotAtPlace(TimeTrialPlaceIn(LID_NSANITYBEACH), &start, FloorAtStart);
  vec spot = TimeTrialClockSpot(LID_NSANITYBEACH, &start, &away, FloorAtStart);

  ASSERT_EQ(own.x, spot.x);
  ASSERT_EQ(own.y, spot.y);
  ASSERT_EQ(own.z, spot.z);
}

#define NOT_TAKEN 0
#define TAKEN     1
#define CLOCKS_ZONE 11
#define ANOTHER_ZONE 13
#define OBJECTS_SHOWN (GOOL_FLAG_DISPLAY | GOOL_FLAG_DISPLAY_C4)

static const time_trial_clock beach_clock = { LID_NSANITYBEACH, CLOCKS_ZONE, { 0, 0, 0 } };
static const level_ahead_list near_the_clock = { { ANOTHER_ZONE, CLOCKS_ZONE }, 2 };
static const level_ahead_list far_from_the_clock = { { ANOTHER_ZONE }, 1 };

UTEST(time_trial, the_clock_shows_while_its_zones_objects_are_there) {
  ASSERT_TRUE(TimeTrialClockIsShown(&beach_clock, NOT_TAKEN, LID_NSANITYBEACH, OBJECTS_SHOWN, &near_the_clock));
}

UTEST(time_trial, a_taken_clock_is_hidden) {
  ASSERT_FALSE(TimeTrialClockIsShown(&beach_clock, TAKEN, LID_NSANITYBEACH, OBJECTS_SHOWN, &near_the_clock));
}

UTEST(time_trial, the_clock_is_hidden_far_from_its_zone) {
  ASSERT_FALSE(TimeTrialClockIsShown(&beach_clock, NOT_TAKEN, LID_NSANITYBEACH, OBJECTS_SHOWN, &far_from_the_clock));
}

UTEST(time_trial, a_levels_clock_is_hidden_in_another_level) {
  ASSERT_FALSE(TimeTrialClockIsShown(&beach_clock, NOT_TAKEN, LID_BONUS, OBJECTS_SHOWN, &near_the_clock));
}

UTEST(time_trial, the_clock_is_hidden_while_all_objects_are) {
  ASSERT_FALSE(TimeTrialClockIsShown(&beach_clock, NOT_TAKEN, LID_NSANITYBEACH, GOOL_FLAG_DISPLAY_C4, &near_the_clock));
}

UTEST(time_trial, the_clock_is_hidden_while_objects_of_category_four_are) {
  ASSERT_FALSE(TimeTrialClockIsShown(&beach_clock, NOT_TAKEN, LID_NSANITYBEACH, GOOL_FLAG_DISPLAY, &near_the_clock));
}

#define PAUSED  0
#define RUNNING 1

UTEST(time_trial, the_clock_turns_while_the_game_runs) {
  ASSERT_EQ(100 + TIME_TRIAL_CLOCK_TURN, TimeTrialClockTurn(100, RUNNING));
}

UTEST(time_trial, the_clock_holds_still_while_paused) {
  ASSERT_EQ(100, TimeTrialClockTurn(100, PAUSED));
}

UTEST(time_trial, the_clocks_turn_wraps_at_a_full_circle) {
  ASSERT_EQ(TIME_TRIAL_CLOCK_TURN - 1, TimeTrialClockTurn(0xFFF, RUNNING));
}

UTEST(time_trial, the_clocks_touch_box_starts_its_reach_before_its_middle) {
  bound touch = TimeTrialClockBound(&start);

  ASSERT_EQ(start.x - TIME_TRIAL_CLOCK_REACH, touch.p1.x);
  ASSERT_EQ(start.y - TIME_TRIAL_CLOCK_REACH, touch.p1.y);
  ASSERT_EQ(start.z - TIME_TRIAL_CLOCK_REACH, touch.p1.z);
}

UTEST(time_trial, the_clocks_touch_box_ends_its_reach_past_its_middle) {
  bound touch = TimeTrialClockBound(&start);

  ASSERT_EQ(start.x + TIME_TRIAL_CLOCK_REACH, touch.p2.x);
  ASSERT_EQ(start.y + TIME_TRIAL_CLOCK_REACH, touch.p2.y);
  ASSERT_EQ(start.z + TIME_TRIAL_CLOCK_REACH, touch.p2.z);
}
