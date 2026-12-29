#include "utest.h"
#include "pc/gfx/mist.h"

#define DRAWN 0
#define ONLY_WRITES_DEPTH 1
#define START    6000
#define COMPLETE (START + MIST_FOG_DEPTH)
#define HALF_WAY (START + MIST_FOG_DEPTH / 2)

static const rgb8 white = { { 255, 255, 255 } };
static const rgb8 black = { { 0, 0, 0 } };
static const rgb8 dark_blue = { { 0, 0, 200 } };
static const mist_range mist = MistFromFog(white, START, 0);
static const mist_range no_mist = { 0 };

static int makes_mist(rgb8 fog_color) {
  const mist_range range = MistFromFog(fog_color, START, 0);

  return MistExists(&range);
}

UTEST(mist, a_zone_with_fog_is_foggy) {
  ASSERT_TRUE(MistZoneIsFoggy(ZONE_FLAG_FOG));
}

UTEST(mist, a_zone_without_fog_is_not_foggy) {
  ASSERT_FALSE(MistZoneIsFoggy(0));
}

UTEST(mist, a_zone_with_fog_and_lightning_is_not_foggy) {
  ASSERT_FALSE(MistZoneIsFoggy(ZONE_FLAG_FOG | ZONE_FLAG_LIGHTNING));
}

UTEST(mist, a_dark_zone_with_fog_is_not_foggy) {
  ASSERT_FALSE(MistZoneIsFoggy(ZONE_FLAG_FOG | ZONE_FLAG_DARK2));
}

UTEST(mist, fog_to_white_is_mist) {
  ASSERT_TRUE(makes_mist(white));
}

UTEST(mist, fog_to_a_colour_with_no_red_or_green_is_mist) {
  ASSERT_TRUE(makes_mist(dark_blue));
}

UTEST(mist, fog_to_black_is_not_mist) {
  ASSERT_FALSE(makes_mist(black));
}

UTEST(mist, mist_starts_where_its_fog_does) {
  ASSERT_EQ(START, MistFromFog(white, START, 0).start_depth);
}

UTEST(mist, mist_is_complete_where_its_fog_is) {
  ASSERT_EQ(START + 4096, MistFromFog(white, START, 0).complete_depth);
}

UTEST(mist, mist_from_nearer_fog_is_complete_in_half_the_depth) {
  ASSERT_EQ(START + 2048, MistFromFog(white, START, 1).complete_depth);
}

UTEST(mist, mist_is_its_fogs_colour) {
  const rgb8 color = MistFromFog(dark_blue, START, 0).color;

  ASSERT_EQ(0, color.r);
  ASSERT_EQ(0, color.g);
  ASSERT_EQ(200, color.b);
}

UTEST(mist, a_thing_where_the_mist_starts_has_none_of_its_colour) {
  ASSERT_EQ(0.0f, MistShareAt(&mist, START));
}

UTEST(mist, a_thing_nearer_than_the_mist_has_none_of_its_colour) {
  ASSERT_EQ(0.0f, MistShareAt(&mist, START - 1000));
}

UTEST(mist, a_thing_just_into_the_mist_has_some_of_its_colour) {
  ASSERT_GT(MistShareAt(&mist, START + 1), 0.0f);
}

UTEST(mist, a_thing_a_quarter_into_the_mist_has_a_quarter_of_its_colour) {
  ASSERT_EQ(0.25f, MistShareAt(&mist, START + MIST_FOG_DEPTH / 4));
}

UTEST(mist, a_thing_half_way_into_the_mist_has_half_its_colour) {
  ASSERT_EQ(0.5f, MistShareAt(&mist, HALF_WAY));
}

UTEST(mist, a_thing_just_short_of_complete_mist_has_some_of_its_own_colour) {
  ASSERT_LT(MistShareAt(&mist, COMPLETE - 1), 1.0f);
}

UTEST(mist, a_thing_where_the_mist_completes_is_all_its_colour) {
  ASSERT_EQ(1.0f, MistShareAt(&mist, COMPLETE));
}

UTEST(mist, a_thing_past_the_mist_is_all_its_colour) {
  ASSERT_EQ(1.0f, MistShareAt(&mist, COMPLETE + 10000));
}

UTEST(mist, a_thing_without_mist_has_none_of_its_colour) {
  ASSERT_EQ(0.0f, MistShareAt(&no_mist, COMPLETE));
}

UTEST(mist, a_thing_three_quarters_misted_is_solid) {
  ASSERT_EQ(1.0f, MistSolidity(0.75f));
}

UTEST(mist, a_thing_thins_out_evenly_from_there) {
  ASSERT_NEAR(0.25f, MistSolidity(0.9375f), 0.001f);
}

UTEST(mist, a_thing_in_complete_mist_is_gone) {
  ASSERT_EQ(0.0f, MistSolidity(1.0f));
}

UTEST(mist, a_thing_drawn_out_of_mist_keeps_all_its_alpha) {
  ASSERT_EQ(0xFFFFFFFFu, MistAlpha(0xFFFFFFFFu, 0, DRAWN));
}

UTEST(mist, a_thing_drawn_in_complete_mist_has_no_alpha) {
  ASSERT_EQ(0u, MistAlpha(0xFFFFFFFFu, 1, DRAWN));
}

UTEST(mist, a_thing_deep_in_the_mist_hides_whats_behind_it) {
  ASSERT_EQ(0xFFFFFFFFu, MistAlpha(0xFFFFFFFFu, 0.9f, ONLY_WRITES_DEPTH));
}
