#include "utest.h"
#include "pc/levelahead.h"

static const eid_t own[2] = { 11, 13 };

UTEST(levelahead, a_neighbours_world_the_eyes_zone_hasnt_got_is_listed) {
  const eid_t theirs[1] = { 21 };
  level_ahead_list ahead = { 0 };

  LevelAheadAddNew(&ahead, own, 2, theirs, 1);
  ASSERT_EQ(1, ahead.count);
  ASSERT_EQ(21u, ahead.names[0]);
}

UTEST(levelahead, a_world_the_eyes_zone_has_isnt_listed) {
  const eid_t theirs[2] = { 13, 21 };
  level_ahead_list ahead = { 0 };

  LevelAheadAddNew(&ahead, own, 2, theirs, 2);
  ASSERT_EQ(1, ahead.count);
  ASSERT_EQ(21u, ahead.names[0]);
}

UTEST(levelahead, a_world_two_neighbours_share_is_listed_once) {
  const eid_t theirs[2] = { 21, 23 };
  const eid_t others[2] = { 23, 25 };
  level_ahead_list ahead = { 0 };

  LevelAheadAddNew(&ahead, own, 2, theirs, 2);
  LevelAheadAddNew(&ahead, own, 2, others, 2);
  ASSERT_EQ(3, ahead.count);
  ASSERT_EQ(25u, ahead.names[2]);
}

UTEST(levelahead, worlds_there_is_no_more_room_for_are_left_out) {
  const eid_t theirs[2] = { 21, 23 };
  level_ahead_list ahead = { 0 };

  ahead.count = LEVEL_AHEAD_NAMES_MAX - 1;
  LevelAheadAddNew(&ahead, own, 2, theirs, 2);
  ASSERT_EQ(LEVEL_AHEAD_NAMES_MAX, ahead.count);
}

UTEST(levelahead, a_pass_draws_as_many_worlds_as_a_zone_has_room_for) {
  ASSERT_EQ(LEVEL_AHEAD_PASS_WORLDS, LevelAheadPassSize(19, 8));
}

UTEST(levelahead, the_last_pass_draws_the_worlds_that_are_left) {
  ASSERT_EQ(3, LevelAheadPassSize(19, 16));
}

#define FIRST_PERSON_DOESNT_APPLY 0
#define FIRST_PERSON_APPLIES  1

UTEST(levelahead, boulders_is_a_boulder_level) {
  ASSERT_TRUE(LevelAheadIsBoulderLevel(LID_BOULDERS));
}

UTEST(levelahead, boulder_dash_is_a_boulder_level) {
  ASSERT_TRUE(LevelAheadIsBoulderLevel(LID_BOULDERDASH));
}

UTEST(levelahead, jungle_rollers_isnt_a_boulder_level) {
  ASSERT_FALSE(LevelAheadIsBoulderLevel(LID_JUNGLEROLLERS));
}

UTEST(levelahead, on_boulders_the_worlds_two_zones_away_are_drawn) {
  ASSERT_EQ(2, LevelAheadWorldSteps(LID_BOULDERS));
}


UTEST(levelahead, on_another_level_only_the_next_zones_worlds_are_drawn) {
  ASSERT_EQ(1, LevelAheadWorldSteps(LID_JUNGLEROLLERS));
}

UTEST(levelahead, in_first_person_on_boulders_objects_three_zones_away_are_made) {
  ASSERT_EQ(3, LevelAheadObjectSteps(FIRST_PERSON_APPLIES, LID_BOULDERS));
}


UTEST(levelahead, on_another_level_only_the_next_zones_objects_are_made) {
  int steps = LevelAheadObjectSteps(FIRST_PERSON_APPLIES, LID_JUNGLEROLLERS);

  ASSERT_EQ(LEVEL_AHEAD_GAMES_OWN_STEPS, steps);
}

UTEST(levelahead, out_of_first_person_only_the_next_zones_objects_are_made) {
  int steps = LevelAheadObjectSteps(FIRST_PERSON_DOESNT_APPLY, LID_BOULDERS);

  ASSERT_EQ(LEVEL_AHEAD_GAMES_OWN_STEPS, steps);
}

#define CHAIN_FIRST 1
#define CHAIN_LAST  5

/* five zones in a row, named 1 to 5: each lists itself and the ones beside it */
static int chain_neighbors(eid_t zone, eid_t *names) {
  int count = 0;

  if (zone > CHAIN_FIRST) { names[count++] = zone - 1; }
  names[count++] = zone;
  if (zone < CHAIN_LAST) { names[count++] = zone + 1; }
  return count;
}

UTEST(levelahead, within_no_steps_of_a_zone_is_only_itself) {
  level_ahead_list zones;

  LevelAheadListWithin(&zones, 3, 0, chain_neighbors);
  ASSERT_EQ(1, zones.count);
  ASSERT_EQ(3u, zones.names[0]);
}

UTEST(levelahead, within_a_step_of_a_zone_are_its_neighbours_each_once) {
  level_ahead_list zones;

  LevelAheadListWithin(&zones, 3, 1, chain_neighbors);
  ASSERT_EQ(3, zones.count);
  ASSERT_TRUE(LevelAheadHasName(zones.names, zones.count, 2));
  ASSERT_TRUE(LevelAheadHasName(zones.names, zones.count, 4));
}

UTEST(levelahead, within_two_steps_of_a_zone_are_its_neighbours_neighbours) {
  level_ahead_list zones;

  LevelAheadListWithin(&zones, 3, 2, chain_neighbors);
  ASSERT_EQ(5, zones.count);
  ASSERT_TRUE(LevelAheadHasName(zones.names, zones.count, 1));
  ASSERT_TRUE(LevelAheadHasName(zones.names, zones.count, 5));
}

static const level_ahead_list made = { { 31 }, 1 };
static const level_ahead_list none = { { 0 }, 0 };

UTEST(levelahead, a_zone_still_far_off_keeps_its_objects) {
  const level_ahead_list far = { { 31 }, 1 };
  level_ahead_list left;

  LevelAheadListLeftBehind(&left, &made, &far, &none);
  ASSERT_EQ(0, left.count);
}

UTEST(levelahead, a_zone_next_to_the_current_one_now_is_left_to_the_game) {
  const level_ahead_list near = { { 31 }, 1 };
  level_ahead_list left;

  LevelAheadListLeftBehind(&left, &made, &none, &near);
  ASSERT_EQ(0, left.count);
}

UTEST(levelahead, a_zone_no_longer_far_off_or_near_has_its_objects_ended) {
  level_ahead_list left;

  LevelAheadListLeftBehind(&left, &made, &none, &none);
  ASSERT_EQ(1, left.count);
  ASSERT_EQ(31u, left.names[0]);
}

UTEST(levelahead, an_original_levels_world_in_memory_is_drawn) {
  ASSERT_TRUE(LevelAheadWorldIsDrawn(0, 1));
}

UTEST(levelahead, an_original_levels_world_not_in_memory_isnt_drawn) {
  ASSERT_FALSE(LevelAheadWorldIsDrawn(0, 0));
}

UTEST(levelahead, a_custom_levels_world_not_in_memory_is_drawn) {
  ASSERT_TRUE(LevelAheadWorldIsDrawn(1, 0));
}

#define BIGGEST_LEVEL_POLYGONS 61890 /* castle machinery's */
#define NEAR_ZONE 1
#define FAR_ZONE 0
#define BACKDROP 1
#define TERRAIN 0

UTEST(levelahead, every_world_of_the_biggest_level_fits) {
  ASSERT_TRUE(LevelAheadWorldFits(BIGGEST_LEVEL_POLYGONS - 4000, 4000));
}

UTEST(levelahead, a_world_reaching_the_most_polygons_fits) {
  ASSERT_TRUE(LevelAheadWorldFits(LEVEL_AHEAD_POLYGONS_MAX - 100, 100));
}

UTEST(levelahead, a_world_one_polygon_past_the_most_doesnt_fit) {
  ASSERT_FALSE(LevelAheadWorldFits(LEVEL_AHEAD_POLYGONS_MAX - 100, 101));
}

UTEST(levelahead, terrain_far_off_is_shown) {
  ASSERT_TRUE(LevelAheadShowsWorld(FAR_ZONE, TERRAIN));
}

UTEST(levelahead, a_backdrop_of_a_near_zone_is_shown) {
  ASSERT_TRUE(LevelAheadShowsWorld(NEAR_ZONE, BACKDROP));
}

UTEST(levelahead, a_backdrop_of_a_zone_far_off_isnt_shown) {
  ASSERT_FALSE(LevelAheadShowsWorld(FAR_ZONE, BACKDROP));
}
