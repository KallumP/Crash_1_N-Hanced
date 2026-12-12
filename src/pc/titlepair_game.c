/*
 * the main menu's pair of players, in the game (pc). see titlepair.h
 */
#include "titlepair.h"
#include "coop.h"
#include "standin.h"
#include "settings.h"
#include "titlestate.h"

extern gool_object *crash;

int TitlePairIsUp() {
  return game_settings.two_players && TitleMainMenuIsUp();
}

static int InPair(gool_object *obj) {
  return obj == crash || obj == MapFollower();
}

/* GoolObjectTransform draws obj where obj->trans is: moved there for the draw, then back where its code keeps it */
void TitlePairTransform(gool_object *obj) {
  vec placed;

  if (!TitlePairIsUp() || !InPair(obj)) {
    GoolObjectTransform(obj);
    return;
  }
  placed = obj->trans;
  obj->trans = TitlePairShownAt(placed);
  obj->trans.y += StandInLiftToHeadY(CoopShownPlayer(obj));
  GoolObjectTransform(obj);
  obj->trans = placed;
}
