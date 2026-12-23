#include "mapfollow.h"
#include "playerlayout.h"
#include "pc/settings.h"
#include "pc/titlestate.h"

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
  if (!game_settings.two_players) { return 0; }
  return TitleMapIsUp() || PlayerLayoutOnScreen() != NO_PLAYER_LAYOUT;
}

void MapFollowerTrack() {
  if (!FollowerIsUp()) { return; }
  if (!follower) { MapFollowerJoin(); }
  if (TitleMapIsUp())
    MapTrailRecord(&trail, &crash->trans, &crash->rot);
}

static map_trail_spot FollowerSpot() {
  player_layout layout;

  layout = PlayerLayoutOnScreen();
  if (layout == NO_PLAYER_LAYOUT) { return MapTrailSpotBehind(&trail, MAP_FOLLOW_DISTANCE); }
  return MapFollowerSpotToLeft(crash->trans, crash->rot, PlayerLayoutGap(layout));
}

int MapFollowerPosed(gool_object *obj) {
  if (obj != follower) { return 0; }
  MapFollowerCopyPose(follower, crash, FollowerSpot());
  return 1;
}
