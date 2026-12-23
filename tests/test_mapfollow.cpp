#include <string.h>
#include "utest.h"
#include "pc/mapfollow.h"

static vec Spot(int32_t x) {
  vec spot = { x, 0, 0 };
  return spot;
}

#define STEP 0x1000

UTEST(mapfollow, a_trail_keeps_each_spot_player_one_moves_to) {
  map_trail trail;
  vec start = Spot(0), along = Spot(STEP);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &along, &facing);
  ASSERT_EQ(0, MapTrailSpotBehind(&trail, STEP).trans.x);
}

UTEST(mapfollow, a_trail_keeps_no_spot_while_player_one_stands) {
  map_trail trail;
  vec start = Spot(0), along = Spot(STEP);
  ang facing = { 0 };
  int i;

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &along, &facing);
  for (i=0;i<MAP_TRAIL_LENGTH;i++)
    MapTrailRecord(&trail, &along, &facing);
  ASSERT_EQ(0, MapTrailSpotBehind(&trail, STEP).trans.x);
}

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

UTEST(mapfollow, the_follower_stands_the_distance_back_along_the_trail) {
  map_trail trail;
  int32_t newest = 5*STEP, distance = 2*STEP + STEP/2;

  WalkedSteps(&trail, 6);
  ASSERT_EQ(newest - distance, MapTrailSpotBehind(&trail, distance).trans.x);
}

UTEST(mapfollow, the_follower_walks_off_its_start_spot_as_player_one_walks) {
  map_trail trail;

  WalkedSteps(&trail, 2);
  ASSERT_EQ(MAP_FOLLOW_DISTANCE - STEP, MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE).trans.x);
}

UTEST(mapfollow, the_follower_stays_on_its_start_spot_while_the_trail_is_shorter_than_the_distance) {
  map_trail trail;
  int32_t beyond_the_walk = 10*STEP;

  WalkedSteps(&trail, 3);
  ASSERT_EQ(MAP_FOLLOW_DISTANCE, MapTrailSpotBehind(&trail, beyond_the_walk).trans.x);
}

UTEST(mapfollow, the_follower_reaches_back_past_where_the_trail_wraps_round) {
  map_trail trail;
  int32_t newest = (MAP_TRAIL_LENGTH + 2)*STEP, distance = 5*STEP + STEP/2;

  WalkedSteps(&trail, MAP_TRAIL_LENGTH + 3);
  ASSERT_EQ(newest - distance, MapTrailSpotBehind(&trail, distance).trans.x);
}

UTEST(mapfollow, the_follower_stands_on_a_spot_exactly_the_distance_back) {
  map_trail trail;

  WalkedSteps(&trail, 6);
  ASSERT_EQ(3*STEP, MapTrailSpotBehind(&trail, 2*STEP).trans.x);
}

UTEST(mapfollow, no_distance_back_is_player_ones_own_spot) {
  map_trail trail;

  WalkedSteps(&trail, 6);
  ASSERT_EQ(5*STEP, MapTrailSpotBehind(&trail, 0).trans.x);
}

UTEST(mapfollow, the_follower_stands_at_the_oldest_kept_spot_once_the_trail_is_full) {
  map_trail trail;
  int32_t oldest_kept = 3*STEP; /* the start spot and the first three steps fell off the end */

  WalkedSteps(&trail, MAP_TRAIL_LENGTH + 3);
  ASSERT_EQ(oldest_kept, MapTrailSpotBehind(&trail, (MAP_TRAIL_LENGTH + 10)*STEP).trans.x);
}

UTEST(mapfollow, a_trail_walked_along_z_puts_the_follower_the_distance_back_along_z) {
  map_trail trail;
  vec start = { 0, 0, 0 }, along = { 0, 0, 2*STEP };
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &along, &facing);
  ASSERT_EQ(STEP, MapTrailSpotBehind(&trail, STEP).trans.z);
}

UTEST(mapfollow, a_trail_keeps_which_way_player_one_faced) {
  map_trail trail;
  vec start = Spot(0), along = Spot(STEP);
  ang ahead = { 0 }, turned = { 0 };

  turned.y = 0x400;
  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &ahead);
  MapTrailRecord(&trail, &along, &turned);
  ASSERT_EQ(0x400, MapTrailSpotBehind(&trail, 0).rot.y);
}

#define WALK_FRAME 7

static void LeaderAndFollower(gool_object *leader, gool_object *follower, gool_object *parent) {
  memset(leader, 0, sizeof(gool_object));
  memset(follower, 0, sizeof(gool_object));
  leader->anim_frame = WALK_FRAME;
  leader->trans = Spot(5*STEP);
  leader->status_b = GOOL_FLAG_COLLIDABLE;
  follower->parent = parent;
}

static map_trail_spot TrailSpot(int32_t x, int32_t turn) {
  map_trail_spot spot = {};

  spot.trans = Spot(x);
  spot.rot.y = turn;
  return spot;
}

UTEST(mapfollow, the_follower_is_in_player_ones_pose) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_EQ((uint32_t)WALK_FRAME, follower.anim_frame);
}

UTEST(mapfollow, the_follower_stands_on_its_trail_spot) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_EQ(2*STEP, follower.trans.x);
}

UTEST(mapfollow, the_follower_faces_the_way_its_spot_faces) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0x400);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_EQ(0x400, follower.rot.y);
}

UTEST(mapfollow, the_follower_keeps_its_own_parent) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_TRUE(follower.parent == &parent);
}

UTEST(mapfollow, the_follower_cant_be_touched) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_FALSE(follower.status_b & GOOL_FLAG_COLLIDABLE);
}

UTEST(mapfollow, the_follower_keeps_player_ones_other_flags) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  leader.status_b |= GOOL_FLAG_INVISIBLE;
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_TRUE(follower.status_b & GOOL_FLAG_INVISIBLE);
}

UTEST(mapfollow, the_follower_plays_player_ones_animation) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);
  gool_anim walk;

  LeaderAndFollower(&leader, &follower, &parent);
  leader.anim_seq = &walk;
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_TRUE(follower.anim_seq == &walk);
}

#define MAP_CRASH_SCALE 0x4CC

UTEST(mapfollow, the_follower_is_player_ones_size) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  leader.scale.x = MAP_CRASH_SCALE;
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_EQ(MAP_CRASH_SCALE, follower.scale.x);
}

#define DRAWN_FORWARD 24u

UTEST(mapfollow, the_follower_is_drawn_as_far_forward_as_player_one) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  leader.size = DRAWN_FORWARD;
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_EQ(DRAWN_FORWARD, follower.size);
}

#define SOME_LIGHT 0x123

UTEST(mapfollow, the_follower_is_lit_as_player_one) {
  gool_object leader, follower, parent;
  map_trail_spot spot = TrailSpot(2*STEP, 0);

  LeaderAndFollower(&leader, &follower, &parent);
  leader.colors.a[0] = SOME_LIGHT;
  MapFollowerCopyPose(&follower, &leader, spot);
  ASSERT_EQ(SOME_LIGHT, follower.colors.a[0]);
}

#define SOME_GAP 0x700
#define QUARTER_TURN 0x400

UTEST(mapfollow, the_spot_to_the_left_is_the_gap_back_along_x) {
  ang facing = {};

  ASSERT_EQ(5*STEP - SOME_GAP, MapFollowerSpotToLeft(Spot(5*STEP), facing, SOME_GAP).trans.x);
}

UTEST(mapfollow, the_spot_to_the_left_is_level_with_player_one) {
  vec player_one = { 0, 2*STEP, 3*STEP };
  ang facing = {};
  map_trail_spot beside;

  beside = MapFollowerSpotToLeft(player_one, facing, SOME_GAP);
  ASSERT_EQ(2*STEP, beside.trans.y);
  ASSERT_EQ(3*STEP, beside.trans.z);
}

UTEST(mapfollow, the_spot_to_the_left_faces_as_player_one) {
  ang turned = {};

  turned.y = QUARTER_TURN;
  ASSERT_EQ(QUARTER_TURN, MapFollowerSpotToLeft(Spot(0), turned, SOME_GAP).rot.y);
}

UTEST(mapfollow, a_fresh_trail_starts_the_follower_the_follow_distance_along_x_from_player_one) {
  map_trail trail;
  vec start = Spot(0);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  ASSERT_EQ(MAP_FOLLOW_DISTANCE, MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE).trans.x);
}

UTEST(mapfollow, after_a_jump_the_follower_is_the_follow_distance_along_x_from_player_one) {
  map_trail trail;
  vec far_off = Spot(MAP_JUMP_DISTANCE * 2);
  ang facing = { 0 };

  WalkedSteps(&trail, 6);
  MapTrailRecord(&trail, &far_off, &facing);
  ASSERT_EQ(MAP_JUMP_DISTANCE * 2 + MAP_FOLLOW_DISTANCE, MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE).trans.x);
}

UTEST(mapfollow, a_move_of_exactly_the_jump_distance_is_a_walk) {
  map_trail trail;
  vec start = Spot(0), far = Spot(MAP_JUMP_DISTANCE);
  ang facing = { 0 };

  MapTrailReset(&trail);
  MapTrailRecord(&trail, &start, &facing);
  MapTrailRecord(&trail, &far, &facing);
  ASSERT_EQ(MAP_JUMP_DISTANCE - MAP_FOLLOW_DISTANCE, MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE).trans.x);
}
