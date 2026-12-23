#include "doublejump_game.h"
#include "doublejump.h"
#include "jumpbits.h"
#include "pad.h"
#include "settings.h"
#include "coop.h"
#include "globals.h"

void DoubleJumpUpdate(gool_object *player) {
  static double_jump jumps[GOOL_PLAYER_COUNT];
  double_jump *jump;
  int tapped;

  if (!game_settings.double_jump || pbak_state) { return; }
  jump = &jumps[CoopPlayerIndex(player)];
  tapped = (CoopPlayerPad(player).tapped & PAD_CROSS) != 0;
  if (DoubleJumpTakeAirJump(jump, player->status_a & CRASH_ON_FLOOR, player->velocity.y, tapped, 0))
    player->status_a |= CRASH_FLOOR_BITS;
}
