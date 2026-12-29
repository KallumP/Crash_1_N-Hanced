#include "utest.h"
#include "pc/shadow_depth.h"

UTEST(shadow_depth, is_where_the_line_of_sight_meets_the_highest_floor_over_the_shadow) {
  /* the floor is a quarter of the way up to the camera */
  ASSERT_EQ(750, ShadowDepth(1000, 4 * SHADOW_FLOOR_OVER_IT));
}

UTEST(shadow_depth, is_hardly_nearer_seen_from_high_above) {
  ASSERT_EQ(990, ShadowDepth(1000, 100 * SHADOW_FLOOR_OVER_IT));
}

UTEST(shadow_depth, is_its_own_seen_from_level_with_the_highest_floor) {
  ASSERT_EQ(1000, ShadowDepth(1000, SHADOW_FLOOR_OVER_IT));
}

UTEST(shadow_depth, is_its_own_seen_from_below) {
  ASSERT_EQ(1000, ShadowDepth(1000, -500));
}

UTEST(shadow_depth, is_worked_out_in_more_than_32_bits) {
  /* 1000000 times the camera's height is over 32 bits */
  ASSERT_EQ(990000, ShadowDepth(1000000, 100 * SHADOW_FLOOR_OVER_IT));
}

UTEST(shadow_depth, a_custom_levels_shadow_is_sunk) {
  ASSERT_TRUE(ShadowIsSunk("ShadC", 1));
}

UTEST(shadow_depth, an_original_levels_shadow_isnt_sunk) {
  ASSERT_FALSE(ShadowIsSunk("ShadC", 0));
}

UTEST(shadow_depth, only_a_shadow_is_sunk) {
  ASSERT_FALSE(ShadowIsSunk("WillC", 1));
}
