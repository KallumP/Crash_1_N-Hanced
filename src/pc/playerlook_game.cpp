#include "playerlook_game.h"
#include "coop.h"

typedef struct {
  ang rot;
  gool_colors colors;
} player_look;

static player_look kept[GOOL_PLAYER_COUNT];

void PlayerLookKeep(gool_object *obj) {
  if (!CoopIsPlayer(obj)) { return; }
  kept[CoopPlayerIndex(obj)] = { obj->rot, obj->colors };
}

void PlayerLookPutBack(gool_object *obj) {
  if (!CoopIsPlayer(obj)) { return; }
  obj->rot = kept[CoopPlayerIndex(obj)].rot;
  obj->colors = kept[CoopPlayerIndex(obj)].colors;
}

/*
 * a model is turned by rot.x less rot.z, pitched by rot.y, then turned by rot.z: with rot.z at the way he
 * travels, the pitch leans him that way while his spin turns him
 */
void PlayerLookLean(gool_object *obj, int32_t way, int32_t tilt) {
  obj->rot.z = way;
  obj->rot.y += tilt;
}
