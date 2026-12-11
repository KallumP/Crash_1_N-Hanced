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

#define FIRST_PERSON_OFF 0
#define FIRST_PERSON_ON  1

UTEST(levelahead, on_boulders_the_worlds_two_zones_away_are_drawn) {
  ASSERT_EQ(2, LevelAheadWorldSteps(LID_BOULDERS));
}

UTEST(levelahead, on_boulder_dash_the_worlds_two_zones_away_are_drawn) {
  ASSERT_EQ(2, LevelAheadWorldSteps(LID_BOULDERDASH));
}

UTEST(levelahead, on_another_level_only_the_next_zones_worlds_are_drawn) {
  ASSERT_EQ(1, LevelAheadWorldSteps(LID_JUNGLEROLLERS));
}

UTEST(levelahead, in_first_person_on_boulders_objects_three_zones_away_are_made) {
  ASSERT_EQ(3, LevelAheadObjectSteps(FIRST_PERSON_ON, LID_BOULDERS));
}

UTEST(levelahead, in_first_person_on_boulder_dash_objects_three_zones_away_are_made) {
  ASSERT_EQ(3, LevelAheadObjectSteps(FIRST_PERSON_ON, LID_BOULDERDASH));
}

UTEST(levelahead, on_another_level_only_the_next_zones_objects_are_made) {
  ASSERT_EQ(1, LevelAheadObjectSteps(FIRST_PERSON_ON, LID_JUNGLEROLLERS));
}

UTEST(levelahead, out_of_first_person_only_the_next_zones_objects_are_made) {
  ASSERT_EQ(1, LevelAheadObjectSteps(FIRST_PERSON_OFF, LID_BOULDERS));
}
