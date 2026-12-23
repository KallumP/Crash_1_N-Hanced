#include "doublejump_game.h"
#include "doublejump.h"
#include "jumpbits.h"
#include "pad.h"
#include "settings.h"
#include "coop.h"
#include "solid.h"
#include "globals.h"

extern gool_object *objects;

static int IsABoxThatBouncesHim(gool_object *obj) {
  gool_header *header;

  if (obj->handle.type != GOOL_OBJECT_HANDLE_TYPE || !obj->global) { return 0; }
  if (!(obj->status_b & GOOL_FLAG_COLLIDABLE)) { return 0; }
  header = reinterpret_cast<gool_header*>(obj->global->items[0]);
  return DoubleJumpBoxBouncesHim(header->type, obj->subtype);
}

static int IsABouncyBoxUnderFeet(gool_object *obj, const bound *footprint, int32_t reach) {
  bound box_bound;

  if (!IsABoxThatBouncesHim(obj)) { return 0; }
  GoolObjectTurnedBound(obj, &box_bound);
  return DoubleJumpBoxIsUnderFeet(footprint, &box_bound, reach);
}

static int LandsOnABoxSoon(gool_object *player) {
  bound footprint;
  int32_t reach;
  int i;

  reach = DoubleJumpLandingReach(player->velocity.y);
  if (reach == 0) { return 0; }
  GoolCalcBound(&test_bound_obj, &player->trans, &footprint);
  for (i=0;i<GOOL_OBJECT_COUNT;i++) {
    if (IsABouncyBoxUnderFeet(&objects[i], &footprint, reach)) { return 1; }
  }
  return 0;
}

/* a jump tapped just above a box is left to the box: he lands and bounces off it */
static int TappedForAnAirJump(gool_object *player) {
  int tapped = (CoopPlayerPad(player).tapped & PAD_CROSS) != 0;

  return tapped && !LandsOnABoxSoon(player);
}

void DoubleJumpUpdate(gool_object *player) {
  static double_jump jumps[GOOL_PLAYER_COUNT];
  double_jump *jump;
  int on_floor, tapped;

  if (!game_settings.double_jump || pbak_state) { return; }
  jump = &jumps[CoopPlayerIndex(player)];
  on_floor = player->status_a & CRASH_ON_FLOOR;
  tapped = TappedForAnAirJump(player);
  if (DoubleJumpTakeAirJump(jump, on_floor, player->velocity.y, tapped))
    player->status_a |= CRASH_FLOOR_BITS;
}
