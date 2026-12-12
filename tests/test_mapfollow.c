#include "utest.h"
#include "pc/mapfollow.h"

static vec Spot(int32_t x) {
  vec spot = { .x = x, .y = 0, .z = 0 };
  return spot;
}

UTEST(mapfollow, a_trail_keeps_each_spot_player_one_moves_to) {
  map_trail trail;
  vec start = Spot(0), along = Spot(0x1000);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &along, &facing);
  ASSERT_EQ(2, trail.count);
}

UTEST(mapfollow, a_trail_keeps_no_spot_while_player_one_stands) {
  map_trail trail;
  vec start = Spot(0);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &start, &facing);
  ASSERT_EQ(1, trail.count);
}

#define STEP 0x1000

/* player one walked along x a step at a time: spots 0 to (steps-1)*STEP */
static void WalkedSteps(map_trail *trail, int steps) {
  ang facing = { 0 };
  vec spot;
  int i;

  MapTrailReset(trail);
  for (i=0;i<steps;i++) {
    spot = Spot(i*STEP);
    MapTrailRecord(trail, &spot, &facing);
  }
}

UTEST(mapfollow, the_follower_stands_the_follow_distance_back_along_the_trail) {
  map_trail trail;

  WalkedSteps(&trail, 6);
  ASSERT_EQ(2*STEP, MapTrailBehind(&trail, 2*STEP + STEP/2)->trans.x);
}

UTEST(mapfollow, the_follower_stands_at_the_trails_start_while_it_is_shorter_than_the_follow_distance) {
  map_trail trail;

  WalkedSteps(&trail, 3);
  ASSERT_EQ(0, MapTrailBehind(&trail, 10*STEP)->trans.x);
}

UTEST(mapfollow, the_follower_reaches_back_past_where_the_trail_wraps_round) {
  map_trail trail;

  WalkedSteps(&trail, MAP_TRAIL_LENGTH + 3);
  ASSERT_EQ((MAP_TRAIL_LENGTH - 4)*STEP, MapTrailBehind(&trail, 5*STEP + STEP/2)->trans.x);
}
