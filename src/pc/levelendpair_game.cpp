/*
 * the level end screen's pair of players, in the game (pc). see levelendpair.h
 */
#include "levelendpair.h"
#include "ns.h"
#include "settings.h"

extern ns_struct ns;

int LevelEndPairIsUp() {
  return game_settings.two_players && ns.ldat && ns.ldat->lid == LID_LEVELEND;
}

/* GoolObjectTransform draws obj where obj->trans is: moved there for the draw, then back where its code keeps it */
void LevelEndPairTransform(gool_object *obj) {
  vec placed;

  placed = obj->trans;
  if (MapFollowerIsInPair(obj))
    obj->trans = LevelEndPairShownAt(placed);
  GoolObjectTransform(obj);
  obj->trans = placed;
}
