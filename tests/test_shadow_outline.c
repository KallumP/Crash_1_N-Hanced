#include "utest.h"
#include "pc/shadow_outline.h"

UTEST(shadow_outline, a_players_shadow_is_outlined_while_hes_in_the_air) {
  ASSERT_TRUE(ShadowOutlined(1, "ShadC", 1, 0));
}

UTEST(shadow_outline, a_shadow_isnt_outlined_with_the_setting_off) {
  ASSERT_FALSE(ShadowOutlined(0, "ShadC", 1, 0));
}

UTEST(shadow_outline, a_players_shadow_isnt_outlined_as_he_stands_on_the_floor) {
  ASSERT_FALSE(ShadowOutlined(1, "ShadC", 1, 1));
}

UTEST(shadow_outline, an_enemys_shadow_isnt_outlined) {
  ASSERT_FALSE(ShadowOutlined(1, "ShadC", 0, 0));
}

UTEST(shadow_outline, only_a_shadow_is_outlined) {
  ASSERT_FALSE(ShadowOutlined(1, "WillC", 1, 0));
}

UTEST(shadow_outline, the_outline_is_the_shadow_a_quarter_bigger_across_the_floor) {
  vec scale;

  scale.x = 0x1000; scale.y = 0x1000; scale.z = 0x1000;
  ShadowOutlineScale(&scale);
  ASSERT_EQ(0x1400, scale.x);
  ASSERT_EQ(0x1000, scale.y);
  ASSERT_EQ(0x1400, scale.z);
}

UTEST(shadow_outline, the_outline_takes_the_blue_out_of_the_floor_as_the_shadow_takes_its_colour_leaving_it_yellow) {
  tgeo_texinfo info;

  memset(&info, 0, sizeof(info));
  info.r = 0x3F; info.g = 0x3F; info.b = 0x3F;
  info.semi_trans = 2;
  ShadowOutlineTint(&info);
  ASSERT_EQ(0, (int)info.r);
  ASSERT_EQ(0, (int)info.g);
  ASSERT_EQ(SHADOW_OUTLINE_BLUE, (int)info.b);
  ASSERT_EQ(2, (int)info.semi_trans); /* the shadow's own blend, taken from the floor */
}
