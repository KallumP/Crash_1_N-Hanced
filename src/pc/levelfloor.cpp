#include "levelfloor.h"

int LevelFloorPick(int32_t floor_nodes_y, int32_t solid_nodes_y, int32_t *floor_height) {
  if (floor_nodes_y == LEVEL_NO_FLOOR && solid_nodes_y == LEVEL_NO_FLOOR) { return 0; }
  *floor_height = floor_nodes_y != LEVEL_NO_FLOOR ? floor_nodes_y : solid_nodes_y;
  return 1;
}
