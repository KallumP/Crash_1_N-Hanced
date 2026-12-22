#include "utest.h"
#include "pc/dark_masks.h"
#include "common.h"

UTEST(dark_masks, the_mask_comes_back_in_lights_out) {
  ASSERT_EQ(1, DarkMasksGivesMaskBack(1, LID_LIGHTSOUT, AKU_AKU_COUNT_PER_MASK));
}

UTEST(dark_masks, the_mask_comes_back_in_fumbling_in_the_dark) {
  ASSERT_EQ(1, DarkMasksGivesMaskBack(1, LID_FUMBLINGINTHEDARK, AKU_AKU_COUNT_PER_MASK));
}

UTEST(dark_masks, the_mask_comes_back_when_crash_had_more_than_one) {
  ASSERT_EQ(1, DarkMasksGivesMaskBack(1, LID_LIGHTSOUT, 2 * AKU_AKU_COUNT_PER_MASK));
}

UTEST(dark_masks, no_mask_comes_back_when_crash_had_none) {
  ASSERT_EQ(0, DarkMasksGivesMaskBack(1, LID_LIGHTSOUT, 0));
}

UTEST(dark_masks, no_mask_comes_back_for_a_count_just_under_one_mask) {
  ASSERT_EQ(0, DarkMasksGivesMaskBack(1, LID_LIGHTSOUT, AKU_AKU_COUNT_PER_MASK - 1));
}

UTEST(dark_masks, no_mask_comes_back_in_the_lab) {
  ASSERT_EQ(0, DarkMasksGivesMaskBack(1, LID_THELAB, AKU_AKU_COUNT_PER_MASK));
}

UTEST(dark_masks, no_mask_comes_back_with_death_proof_gems_off) {
  ASSERT_EQ(0, DarkMasksGivesMaskBack(0, LID_LIGHTSOUT, AKU_AKU_COUNT_PER_MASK));
}
