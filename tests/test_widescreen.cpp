#include "utest.h"
#include "common.h"
#include "pc/widescreen.h"
#include "pc/screen_fit.h"

UTEST(widescreen, a_level_is_wide_with_the_setting_on) {
  ASSERT_TRUE(WidescreenApplies(1, LID_NSANITYBEACH));
}

UTEST(widescreen, a_level_isnt_wide_with_the_setting_off) {
  ASSERT_FALSE(WidescreenApplies(0, LID_NSANITYBEACH));
}

UTEST(widescreen, a_screen_that_isnt_a_level_isnt_wide) {
  ASSERT_FALSE(WidescreenApplies(1, LID_TITLE));
}

UTEST(widescreen, the_blinking_tokens_off_screen_spot_moves_past_a_wide_pictures_edge) {
  ASSERT_EQ(SCREEN_PLANE_WIDE_HIDDEN_X, WidescreenKeepOffScreen(SCREEN_PLANE_BLINK_OFF_X));
}

UTEST(widescreen, a_hud_object_on_screen_stays_where_it_is) {
  ASSERT_EQ(-51200, WidescreenKeepOffScreen(-51200));
}

UTEST(widescreen, an_x_just_short_of_the_blinking_tokens_spot_stays_where_it_is) {
  ASSERT_EQ(SCREEN_PLANE_BLINK_OFF_X - 1, WidescreenKeepOffScreen(SCREEN_PLANE_BLINK_OFF_X - 1));
}

UTEST(widescreen, an_x_just_past_the_blinking_tokens_spot_stays_where_it_is) {
  ASSERT_EQ(SCREEN_PLANE_BLINK_OFF_X + 1, WidescreenKeepOffScreen(SCREEN_PLANE_BLINK_OFF_X + 1));
}

UTEST(widescreen, a_hud_object_in_a_wide_level_is_kept_off_screen) {
  ASSERT_TRUE(WidescreenKeepsHudOffScreen(1, GOOL_FLAG_2D));
}

UTEST(widescreen, a_hud_object_in_a_level_that_isnt_wide_is_drawn_where_it_is) {
  ASSERT_FALSE(WidescreenKeepsHudOffScreen(0, GOOL_FLAG_2D));
}

UTEST(widescreen, an_object_in_the_world_is_drawn_where_it_is) {
  ASSERT_FALSE(WidescreenKeepsHudOffScreen(1, 0));
}

UTEST(widescreen, a_backdrop_in_a_4_by_3_picture_keeps_its_width) {
  ASSERT_EQ(-3000, WidescreenStretchX(-3000, PICTURE_COLUMNS));
}

UTEST(widescreen, a_backdrop_in_a_wide_picture_stretches_to_its_width) {
  ASSERT_EQ(-6000, WidescreenStretchX(-3000, PICTURE_COLUMNS * 2));
}

UTEST(widescreen, the_bridge_levels_mist_on_the_screen_stretches) {
  ASSERT_TRUE(WidescreenStretchesOnScreen(1, BRIDGE_EXEC_EID, GOOL_FLAG_2D));
}

UTEST(widescreen, a_bridge_in_the_level_doesnt_stretch) {
  ASSERT_FALSE(WidescreenStretchesOnScreen(1, BRIDGE_EXEC_EID, 0));
}

UTEST(widescreen, another_object_on_the_screen_doesnt_stretch) {
  ASSERT_FALSE(WidescreenStretchesOnScreen(1, GOOL_CRASH_EXEC_EID, GOOL_FLAG_2D));
}

UTEST(widescreen, the_bridge_levels_mist_in_a_level_that_isnt_wide_doesnt_stretch) {
  ASSERT_FALSE(WidescreenStretchesOnScreen(0, BRIDGE_EXEC_EID, GOOL_FLAG_2D));
}
