/*
 * player two's follower on the island map, in the game (pc). see mapfollow.h
 */
#include "mapfollow.h"
#include "globals.h"
#include "ns.h"
#include "pc/settings.h"
#include "pc/coop.h"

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

static int OnTheMap() {
  return ns.ldat && ns.ldat->lid == LID_TITLE && title_state == COOP_MAP_TITLE_STATE;
}

gool_object *MapFollower() {
  return follower;
}

static void MapFollowerJoin() {
  gool_object *joined;

  joined = GoolCrashProgramCreate();
  if (ISERRORCODE(joined)) { return; }
  follower = joined;
  MapTrailReset(&trail);
}

void MapFollowerTrack() {
  if (!game_settings.two_players || !OnTheMap()) { return; }
  if (!follower) { MapFollowerJoin(); }
  MapTrailRecord(&trail, &crash->trans, &crash->rot);
}

int MapFollowerPosed(gool_object *obj) {
  if (obj != follower) { return 0; }
  MapFollowerCopyPose(follower, crash, MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE));
  return 1;
}
