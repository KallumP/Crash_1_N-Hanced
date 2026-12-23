#include "utest.h"
#include "pc/dark_object_light.h"

static const int32_t mask_dark_dist = 75;

static vec WorldPoint(int32_t x, int32_t y, int32_t z) {
  vec point;
  point.x = x << 8;
  point.y = y << 8;
  point.z = z << 8;
  return point;
}

UTEST(dark_object_light, an_object_beside_crash_is_lit_fully_from_his_side) {
  vec light = DarkObjectLight(WorldPoint(-1000, 0, 0), WorldPoint(0, 0, 0), mask_dark_dist);
  ASSERT_EQ(6000, light.x);
}

UTEST(dark_object_light, an_object_out_of_reach_gets_no_light_from_the_side) {
  vec light = DarkObjectLight(WorldPoint(-7000, 0, 0), WorldPoint(0, 0, 0), mask_dark_dist);
  ASSERT_EQ(0, light.x);
}

UTEST(dark_object_light, a_platform_crash_stands_on_is_lit_from_above) {
  vec light = DarkObjectLight(WorldPoint(200, 0, 0), WorldPoint(0, 0, 0), mask_dark_dist);
  ASSERT_EQ(6000, light.y);
}
