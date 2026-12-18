#include "death_proof_gems_game.h"
#include "globals.h"
#include "pc/settings.h"

death_proof_boxes death_proof_level_boxes;
death_proof_counts death_proof_box_counts;

int DeathProofGemsOn(void) {
  return game_settings.death_proof_gems && !pbak_state;
}
