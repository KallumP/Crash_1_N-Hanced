#include "utest.h"
#include "pc/gfx/mist.h"

#define IN_FOG 1
#define NOT_IN_FOG 0

static const rgb8 white = { { 255, 255, 255 } };
static const rgb8 black = { { 0, 0, 0 } };
static const mist_range mist = { 6000, 10000, { { 255, 255, 255 } } };
static const mist_range no_mist = { 0 };

static int is_misty(int in_fog, rgb8 color) {
  const mist_range range = MistFromFog(in_fog, color, 6000, 10000);

  return MistIsIn(&range);
}

UTEST(mist, fog_to_white_is_mist) {
  ASSERT_TRUE(is_misty(IN_FOG, white));
}

UTEST(mist, fog_to_black_is_not_mist) {
  ASSERT_FALSE(is_misty(IN_FOG, black));
}

UTEST(mist, a_zone_without_fog_has_no_mist) {
  ASSERT_FALSE(is_misty(NOT_IN_FOG, white));
}

UTEST(mist, mist_is_complete_where_its_fog_is) {
  ASSERT_EQ(10000, MistFromFog(IN_FOG, white, 6000, 10000).complete);
}

UTEST(mist, mist_starts_where_its_fog_does) {
  ASSERT_EQ(6000, MistFromFog(IN_FOG, white, 6000, 10000).start);
}

UTEST(mist, mist_is_its_fogs_colour) {
  ASSERT_EQ(255, MistFromFog(IN_FOG, white, 6000, 10000).color.g);
}

UTEST(mist, a_thing_nearer_than_the_mist_has_none_of_its_colour) {
  ASSERT_EQ(0.0f, MistShareAt(&mist, 5000));
}

UTEST(mist, a_thing_half_way_into_the_mist_has_half_its_colour) {
  ASSERT_EQ(0.5f, MistShareAt(&mist, 8000));
}

UTEST(mist, a_thing_past_the_mist_is_all_its_colour) {
  ASSERT_EQ(1.0f, MistShareAt(&mist, 20000));
}

UTEST(mist, a_thing_without_mist_has_none_of_its_colour) {
  ASSERT_EQ(0.0f, MistShareAt(&no_mist, 20000));
}

UTEST(mist, a_thing_part_way_into_the_mist_is_solid) {
  ASSERT_EQ(1.0f, MistSolidity(MIST_THINS_FROM));
}

UTEST(mist, a_thing_fades_out_as_the_mist_completes) {
  ASSERT_NEAR(0.5f, MistSolidity((1 + MIST_THINS_FROM) / 2), 0.001f);
}

UTEST(mist, a_thing_in_complete_mist_is_gone) {
  ASSERT_EQ(0.0f, MistSolidity(1.0f));
}
