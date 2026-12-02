#include "utest.h"
#include "pc/islandcam.h"

#define MAP_TILT -0x9F /* every point of the map's camera path tilts down this much */

UTEST(islandcam, a_points_turn_about_the_island_is_its_rot_x) {
  zone_path_point point = { .rot_x = 0x2E0, .rot_y = MAP_TILT };

  ASSERT_EQ(0x2E0, IslandCamPointTurn(&point));
}
