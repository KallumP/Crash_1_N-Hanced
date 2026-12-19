#include "hyperspin_game.h"
#include "hyperspin.h"
#include "pad.h"
#include "settings.h"
#include "coop.h"
#include "globals.h"

static hyper_spin hypers[GOOL_PLAYER_COUNT];

void HyperSpinPlayerUpdate(gool_object *player) {
  hyper_spin *hyper;

  hyper = &hypers[CoopPlayerIndex(player)];
  if (!game_settings.hyper_spin || pbak_state) {
    *hyper = {};
    return;
  }
  HyperSpinUpdate(hyper, (CoopPlayerPad(player).tapped & PAD_SQUARE) != 0);
}
