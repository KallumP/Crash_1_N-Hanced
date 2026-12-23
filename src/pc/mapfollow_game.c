/*
 * player two's follower on the title level and the level end screen, in the game (pc). see mapfollow.h
 */
#include "mapfollow.h"
#include "titlepair.h"
#include "levelendpair.h"
#include "ns.h"
#include "pc/settings.h"
#include "pc/titlestate.h"

extern ns_struct ns;
extern gool_object *crash;

static map_trail trail;
static gool_object *follower;

void MapFollowerClear() {
  follower = 0;
}

void MapFollowerForget(gool_object *obj) {
  if (obj == follower)
    follower = 0;
}

gool_object *MapFollower() {
  return follower;
}

int MapFollowerIsInPair(gool_object *obj) {
  return obj == crash || obj == follower;
}

static void MapFollowerJoin() {
  gool_object *joined;

  joined = GoolTwinCreate(crash);
  if (ISERRORCODE(joined)) { return; }
  follower = joined;
  MapTrailReset(&trail);
}

static int FollowerIsUp() {
  return (game_settings.two_players && TitleMapIsUp())
    || TitlePairIsUp()
    || LevelEndPairIsUp();
}

void MapFollowerTrack() {
  if (!FollowerIsUp()) { return; }
  if (!follower) { MapFollowerJoin(); }
  if (TitleMapIsUp())
    MapTrailRecord(&trail, &crash->trans, &crash->rot);
}

static map_trail_spot FollowerSpot() {
  if (TitlePairIsUp()) { return TitlePairSpotBeside(crash->trans, crash->rot); }
  if (LevelEndPairIsUp()) { return LevelEndPairSpotBeside(crash->trans, crash->rot); }
  return MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE);
}

int MapFollowerPosed(gool_object *obj) {
  if (obj != follower) { return 0; }
  MapFollowerCopyPose(follower, crash, FollowerSpot());
  return 1;
}
