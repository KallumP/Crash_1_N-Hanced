#include "utest.h"
#include "pc/levelfloor.h"

#define FLOOR_Y 500
#define SOLID_Y 700
#define HEIGHT_BEFORE 123

UTEST(levelfloor, floor_is_found_at_its_height) {
  int32_t height = HEIGHT_BEFORE;

  ASSERT_TRUE(LevelFloorPick(FLOOR_Y, LEVEL_NO_FLOOR, &height));
  ASSERT_EQ(FLOOR_Y, height);
}

UTEST(levelfloor, solid_ground_is_found_at_its_height) {
  int32_t height = HEIGHT_BEFORE;

  ASSERT_TRUE(LevelFloorPick(LEVEL_NO_FLOOR, SOLID_Y, &height));
  ASSERT_EQ(SOLID_Y, height);
}

UTEST(levelfloor, floor_counts_before_solid_ground) {
  int32_t height = HEIGHT_BEFORE;

  LevelFloorPick(FLOOR_Y, SOLID_Y, &height);
  ASSERT_EQ(FLOOR_Y, height);
}

UTEST(levelfloor, a_height_is_left_alone_with_no_floor) {
  int32_t height = HEIGHT_BEFORE;

  LevelFloorPick(LEVEL_NO_FLOOR, LEVEL_NO_FLOOR, &height);
  ASSERT_EQ(HEIGHT_BEFORE, height);
}
