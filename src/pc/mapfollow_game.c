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

int TitlePairIsUp() {
  return game_settings.two_players && TitleMainMenuIsUp();
}

static int FollowerIsUp() {
  return game_settings.two_players && (TitleMapIsUp() || TitleMainMenuIsUp());
}

void MapFollowerTrack() {
  if (!FollowerIsUp()) { return; }
  if (!follower) { MapFollowerJoin(); }
  MapTrailRecord(&trail, &crash->trans, &crash->rot);
}

int MapFollowerPosed(gool_object *obj) {
  if (obj != follower) { return 0; }
  if (TitlePairIsUp())
    MapFollowerCopyPose(follower, crash, TitlePairSpotBeside(crash->trans, crash->rot));
  else
    MapFollowerCopyPose(follower, crash, MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE));
  return 1;
}

vec TitlePairShownTrans(gool_object *obj) {
  if (!TitlePairIsUp() || (obj != crash && obj != follower)) { return obj->trans; }
  return TitlePairShownAt(obj->trans);
}
