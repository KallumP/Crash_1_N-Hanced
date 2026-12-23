#include "playerpair.h"
#include "coop.h"
#include "mapfollow.h"
#include "ns.h"
#include "settings.h"
#include "standin.h"
#include "titlestate.h"

extern ns_struct ns;
extern gool_object *crash;

player_pair PlayerPairOnScreen() {
  if (!ns.ldat) { return NO_PLAYER_PAIR; }
  return PlayerPairFor(game_settings.two_players, ns.ldat->lid, TitleScreenShowing());
}

static int IsCrashOrFollower(gool_object *obj) {
  return obj == crash || obj == MapFollower();
}

static vec DrawnAt(player_pair pair, gool_object *obj) {
  vec drawn_at;

  drawn_at = PlayerPairShownAt(pair, obj->trans);
  if (pair == MAIN_MENU_PAIR)
    drawn_at.y += StandInLiftToHeadY(CoopShownPlayer(obj));
  return drawn_at;
}

void PlayerPairTransform(gool_object *obj) {
  player_pair pair;
  vec placed;

  pair = PlayerPairOnScreen();
  if (pair == NO_PLAYER_PAIR || !IsCrashOrFollower(obj)) {
    GoolObjectTransform(obj);
    return;
  }
  placed = obj->trans;
  obj->trans = DrawnAt(pair, obj);
  GoolObjectTransform(obj);
  obj->trans = placed;
}
