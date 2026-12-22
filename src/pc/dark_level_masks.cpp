#include "dark_level_masks.h"
#include "common.h"

static int IsDarkLevel(uint32_t lid) {
  return lid == LID_LIGHTSOUT || lid == LID_FUMBLINGINTHEDARK;
}

int ShouldGiveMaskBack(int death_proof, uint32_t lid, uint32_t aku_aku_count) {
  if (!death_proof || !IsDarkLevel(lid)) { return 0; }
  return aku_aku_count >= AKU_AKU_COUNT_PER_MASK;
}
