#include <stdlib.h>
#include "islandcam.h"

#define FULL_TURN 0x1000

/* how far apart two angles are, the short way round */
static int32_t TurnBetween(int32_t a, int32_t b) {
  int32_t delta;

  delta = ((b - a) % FULL_TURN + FULL_TURN) % FULL_TURN;
  return delta > FULL_TURN / 2 ? FULL_TURN - delta : delta;
}

int IslandCamPointFaces(const zone_path_point *point, int32_t angle) {
  return TurnBetween(point->rot_x, angle) < ISLAND_CAM_FACING;
}

int16_t IslandCamPointTurn(const zone_path_point *point) {
  return point->rot_x;
}
