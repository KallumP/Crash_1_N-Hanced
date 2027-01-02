#include "islandcam.h"

int16_t IslandCamPointTurn(const zone_path_point *point) {
  return point->rot_x;
}
