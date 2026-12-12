/*
 * player two's follower on the title level, in the game (pc). see mapfollow.h
 */
#include "mapfollow.h"
#include "titlepair.h"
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

static void MapFollowerJoin() {
  gool_object *joined;

  joined = GoolTwinCreate(crash);
  if (ISERRORCODE(joined)) { return; }
  follower = joined;
  MapTrailReset(&trail);
}

static int FollowerIsUp() {
  return (game_settings.two_players && TitleMapIsUp()) || TitlePairIsUp();
}

void MapFollowerTrack() {
  if (!FollowerIsUp()) { return; }
  if (!follower) { MapFollowerJoin(); }
  if (TitleMapIsUp())
    MapTrailRecord(&trail, &crash->trans, &crash->rot);
}

int MapFollowerPosed(gool_object *obj) {
  map_trail_spot spot;

  if (obj != follower) { return 0; }
  spot = TitlePairIsUp() ? TitlePairSpotBeside(crash->trans, crash->rot)
    : MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE);
  MapFollowerCopyPose(follower, crash, spot);
  return 1;
}
