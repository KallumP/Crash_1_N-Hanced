#include "playerlayout.h"
#include "coop.h"
#include "mapfollow.h"
#include "ns.h"
#include "settings.h"
#include "standin.h"
#include "titlestate.h"

extern ns_struct ns;
extern gool_object *crash;

static players_shown PlayersShown() {
  if (game_settings.two_players) { return BOTH_PLAYERS; }
  if (StandInTakesPlaceOf(COOP_PLAYER_ONE)) { return LONE_MODEL; }
  return LONE_CRASH;
}

player_layout PlayerLayoutOnScreen() {
  if (!ns.ldat) { return NO_PLAYER_LAYOUT; }
  return PlayerLayoutFor(PlayersShown(), ns.ldat->lid, TitleScreenShowing());
}

static int IsCrashOrFollower(gool_object *obj) {
  return obj == crash || obj == MapFollower();
}

static vec DrawnAt(player_layout layout, gool_object *obj) {
  vec drawn_at;

  drawn_at = PlayerLayoutShownAt(layout, obj->trans);
  if (PlayerLayoutLiftsModelsToHead(layout))
    drawn_at.y += StandInLiftToHeadY(CoopShownPlayer(obj));
  return drawn_at;
}

static player_layout LayoutPlacing(gool_object *obj) {
  if (!IsCrashOrFollower(obj)) { return NO_PLAYER_LAYOUT; }
  return PlayerLayoutOnScreen();
}

void PlayerLayoutTransform(gool_object *obj) {
  player_layout layout;
  vec placed;

  layout = LayoutPlacing(obj);
  if (layout == NO_PLAYER_LAYOUT) {
    GoolObjectTransform(obj);
    return;
  }
  placed = obj->trans;
  obj->trans = DrawnAt(layout, obj);
  GoolObjectTransform(obj);
  obj->trans = placed;
}
