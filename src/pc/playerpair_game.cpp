#include "playerpair.h"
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

player_pair PlayerPairOnScreen() {
  if (!ns.ldat) { return NO_PLAYER_PAIR; }
  return PlayerPairFor(PlayersShown(), ns.ldat->lid, TitleScreenShowing());
}

static int IsCrashOrFollower(gool_object *obj) {
  return obj == crash || obj == MapFollower();
}

static vec DrawnAt(player_pair pair, gool_object *obj) {
  vec drawn_at;

  drawn_at = PlayerPairShownAt(pair, obj->trans);
  if (PlayerPairLiftsModelsToHead(pair))
    drawn_at.y += StandInLiftToHeadY(CoopShownPlayer(obj));
  return drawn_at;
}

static player_pair PairPlacing(gool_object *obj) {
  if (!IsCrashOrFollower(obj)) { return NO_PLAYER_PAIR; }
  return PlayerPairOnScreen();
}

void PlayerPairTransform(gool_object *obj) {
  player_pair pair;
  vec placed;

  pair = PairPlacing(obj);
  if (pair == NO_PLAYER_PAIR) {
    GoolObjectTransform(obj);
    return;
  }
  placed = obj->trans;
  obj->trans = DrawnAt(pair, obj);
  GoolObjectTransform(obj);
  obj->trans = placed;
}
