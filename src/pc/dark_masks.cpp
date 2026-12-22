#include "dark_masks.h"
#include "common.h"

static int IsDarkLevel(uint32_t lid) {
  return lid == LID_LIGHTSOUT || lid == LID_FUMBLINGINTHEDARK;
}

int DarkMasksToGiveBack(int on, uint32_t lid, uint32_t saved_count) {
  uint32_t masks;

  if (!on || !IsDarkLevel(lid)) { return 0; }
  masks = saved_count / DARK_MASKS_STEP;
  if (masks > DARK_MASKS_MOST) { return DARK_MASKS_MOST; }
  return masks;
}

int DarkMasksGivesMaskBack(int death_proof, uint32_t lid, uint32_t aku_aku_count) {
  return -1;
}
