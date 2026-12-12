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
extern gool_handle handles[8];

#define PLAYER_HANDLE 6

static map_trail trail;
static gool_object *follower;

/* it goes with the object pool, and with each map screen's objects */
void MapFollowerForget(gool_object *obj) {
  if (!obj || obj == follower)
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

  joined = GoolCrashLikeCreate(&handles[PLAYER_HANDLE]);
  if (ISERRORCODE(joined)) { return; }
  follower = joined;
  MapTrailReset(&trail);
}

/* the follower is posed instead of running its own code: returns whether obj is it */
int MapFollowerPoses(gool_object *obj) {
  if (obj == crash && game_settings.two_players && OnTheMap()) {
    if (!follower) { MapFollowerJoin(); }
    MapTrailRecord(&trail, &crash->trans, &crash->rot, MAP_FACING_RIGHT);
    return 0;
  }
  if (!follower || obj != follower) { return 0; }
  MapFollowerPose(follower, crash, MapTrailBehind(&trail, MAP_FOLLOW_DISTANCE));
  return 1;
}
