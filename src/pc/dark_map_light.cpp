#include "dark_map_light.h"

static const int32_t all_dark = 4096;

static int32_t DistanceToLight(vec corner_in_level, vec light) {
  return abs(corner_in_level.x - light.x)
    + abs(corner_in_level.y - light.y)
    + abs(corner_in_level.z - light.z);
}

int32_t DarkMapCornerShade(vec corner_in_level, vec light, int32_t ambient,
  uint32_t shamt_add, uint32_t shamt_sub) {
  int32_t distance = DistanceToLight(corner_in_level, light);
  int32_t shade = distance + (distance >> shamt_add) - (distance >> shamt_sub);
  return limit(shade + ambient, 0, all_dark);
}
