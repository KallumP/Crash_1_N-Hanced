#include <string.h>
#include "utest.h"
#include "pc/mapfollow.h"

static vec Spot(int32_t x) {
  vec spot = { .x = x, .y = 0, .z = 0 };
  return spot;
}

static int32_t NewestX(map_trail *trail) {
  return trail->spots[trail->newest].trans.x;
}

static int32_t BeforeNewestX(map_trail *trail) {
  return trail->spots[(trail->newest + MAP_TRAIL_LENGTH - 1) % MAP_TRAIL_LENGTH].trans.x;
}

UTEST(mapfollow, a_trail_keeps_each_spot_player_one_moves_to) {
  map_trail trail;
  vec start = Spot(0), along = Spot(0x1000);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing, MAP_FACING_RIGHT);
  MapTrailRecord(&trail, &along, &facing, MAP_FACING_RIGHT);
  ASSERT_EQ(0x1000, NewestX(&trail));
  ASSERT_EQ(0, BeforeNewestX(&trail));
}

UTEST(mapfollow, a_trail_keeps_no_spot_while_player_one_stands) {
  map_trail trail;
  vec start = Spot(0), along = Spot(0x1000);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing, MAP_FACING_RIGHT);
  MapTrailRecord(&trail, &along, &facing, MAP_FACING_RIGHT);
  MapTrailRecord(&trail, &along, &facing, MAP_FACING_RIGHT);
  ASSERT_EQ(0, BeforeNewestX(&trail));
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
    MapTrailRecord(trail, &spot, &facing, MAP_FACING_RIGHT);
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
  ASSERT_EQ(-MAP_FOLLOW_DISTANCE, MapTrailBehind(&trail, 10*STEP)->trans.x);
}

UTEST(mapfollow, the_follower_reaches_back_past_where_the_trail_wraps_round) {
  map_trail trail;

  WalkedSteps(&trail, MAP_TRAIL_LENGTH + 3);
  ASSERT_EQ((MAP_TRAIL_LENGTH - 4)*STEP, MapTrailBehind(&trail, 5*STEP + STEP/2)->trans.x);
}

#define WALK_FRAME 7

/* player one mid-walk, collidable, and a follower placed under its own parent */
static void LeaderAndFollower(gool_object *leader, gool_object *follower, gool_object *parent) {
  memset(leader, 0, sizeof(gool_object));
  memset(follower, 0, sizeof(gool_object));
  leader->anim_frame = WALK_FRAME;
  leader->trans = Spot(5*STEP);
  leader->status_b = GOOL_FLAG_COLLIDABLE;
  follower->parent = parent;
}

static map_trail_spot TrailSpot(int32_t x, int32_t turn) {
  map_trail_spot spot = { .trans = Spot(x) };

  spot.rot.y = turn;
  return spot;
}

UTEST(mapfollow, the_follower_is_in_player_ones_pose) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerPose(&follower, &leader, &spot);
  ASSERT_EQ((uint32_t)WALK_FRAME, follower.anim_frame);
}

UTEST(mapfollow, the_follower_stands_on_its_trail_spot) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerPose(&follower, &leader, &spot);
  ASSERT_EQ(2*STEP, follower.trans.x);
}

UTEST(mapfollow, the_follower_faces_the_way_player_one_walked_from_its_spot) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0x400);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerPose(&follower, &leader, &spot);
  ASSERT_EQ(0x400, follower.rot.y);
}

UTEST(mapfollow, the_follower_keeps_its_own_parent) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerPose(&follower, &leader, &spot);
  ASSERT_TRUE(follower.parent == &parent);
}

UTEST(mapfollow, the_follower_cant_be_touched) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerPose(&follower, &leader, &spot);
  ASSERT_FALSE(follower.status_b & GOOL_FLAG_COLLIDABLE);
}

UTEST(mapfollow, a_fresh_trail_puts_the_follower_the_follow_distance_behind_player_one) {
  map_trail trail;
  vec start = Spot(0);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing, MAP_FACING_RIGHT);
  ASSERT_EQ(-MAP_FOLLOW_DISTANCE, MapTrailBehind(&trail, MAP_FOLLOW_DISTANCE)->trans.x);
}

UTEST(mapfollow, a_fresh_trail_puts_the_follower_behind_player_one_facing_left) {
  map_trail trail;
  vec start = Spot(0);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing, MAP_FACING_LEFT);
  ASSERT_EQ(MAP_FOLLOW_DISTANCE, MapTrailBehind(&trail, MAP_FOLLOW_DISTANCE)->trans.x);
}

UTEST(mapfollow, after_a_jump_the_follower_is_the_follow_distance_behind_player_one) {
  map_trail trail;
  vec far_off = Spot(MAP_JUMP_DISTANCE * 2);
  ang facing = { 0 };

  WalkedSteps(&trail, 6);
  MapTrailRecord(&trail, &far_off, &facing, MAP_FACING_RIGHT);
  ASSERT_EQ(MAP_JUMP_DISTANCE * 2 - MAP_FOLLOW_DISTANCE, MapTrailBehind(&trail, MAP_FOLLOW_DISTANCE)->trans.x);
}
