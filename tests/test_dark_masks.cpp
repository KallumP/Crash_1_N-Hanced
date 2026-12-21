#include "utest.h"
#include "pc/dark_masks.h"
#include "common.h"

#define LIT_LEVEL 9 /* N. Sanity Beach */

UTEST(dark_masks, one_mask_comes_back_in_lights_out) {
  ASSERT_EQ(1, DarkMasksToGiveBack(1, LID_LIGHTSOUT, DARK_MASKS_STEP));
}

UTEST(dark_masks, one_mask_comes_back_in_fumbling_in_the_dark) {
  ASSERT_EQ(1, DarkMasksToGiveBack(1, LID_FUMBLINGINTHEDARK, DARK_MASKS_STEP));
}

UTEST(dark_masks, two_masks_come_back) {
  ASSERT_EQ(2, DarkMasksToGiveBack(1, LID_LIGHTSOUT, 2 * DARK_MASKS_STEP));
}

UTEST(dark_masks, three_masks_come_back_as_two) {
  ASSERT_EQ(2, DarkMasksToGiveBack(1, LID_LIGHTSOUT, 3 * DARK_MASKS_STEP));
}

UTEST(dark_masks, the_biggest_count_comes_back_as_two) {
  ASSERT_EQ(2, DarkMasksToGiveBack(1, LID_LIGHTSOUT, UINT32_MAX));
}

UTEST(dark_masks, no_mask_comes_back_when_crash_had_none) {
  ASSERT_EQ(0, DarkMasksToGiveBack(1, LID_LIGHTSOUT, 0));
}

UTEST(dark_masks, no_mask_comes_back_in_a_lit_level) {
  ASSERT_EQ(0, DarkMasksToGiveBack(1, LIT_LEVEL, DARK_MASKS_STEP));
}

UTEST(dark_masks, no_mask_comes_back_with_the_settings_off) {
  ASSERT_EQ(0, DarkMasksToGiveBack(0, LID_LIGHTSOUT, DARK_MASKS_STEP));
}
