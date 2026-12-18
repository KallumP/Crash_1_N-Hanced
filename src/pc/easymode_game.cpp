#include "easymode_game.h"
#include "globals.h"
#include "pc/settings.h"

easy_mode_boxes easy_boxes;
easy_mode_counts easy_counts;

int EasyModeOn(void) {
  return game_settings.death_proof_gems && !pbak_state;
}
