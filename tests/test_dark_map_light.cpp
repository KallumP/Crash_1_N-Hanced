#include "utest.h"
#include "pc/dark_map_light.h"

static const int32_t mask_ambient = -8000;
static const uint32_t lights_out_shamt_add = 10;
static const uint32_t lights_out_shamt_sub = 0;

static vec LevelPoint(int32_t x, int32_t y, int32_t z) {
  vec point;
  point.x = x;
  point.y = y;
  point.z = z;
  return point;
}

static int32_t ShadeWithMask(vec corner) {
  return DarkMapCornerShade(corner, LevelPoint(0, 0, 0), mask_ambient,
    lights_out_shamt_add, lights_out_shamt_sub);
}

UTEST(dark_map_light, a_corner_at_the_mask_is_fully_lit) {
  ASSERT_EQ(0, ShadeWithMask(LevelPoint(0, 0, 0)));
}

UTEST(dark_map_light, a_corner_far_from_the_mask_is_fully_dark) {
  ASSERT_EQ(4096, ShadeWithMask(LevelPoint(13000000, 0, 0)));
}

UTEST(dark_map_light, a_corner_part_way_out_is_part_lit) {
  ASSERT_EQ(1000, ShadeWithMask(LevelPoint(9216000, 0, 0)));
}
