#include "utest.h"
#include "pc/islandcam.h"

#define MAP_TILT -0x9F /* every point of the map's camera path tilts down this much */

UTEST(islandcam, a_point_turned_to_the_spot_faces_it) {
  zone_path_point point = { .rot_x = 0x2E0, .rot_y = MAP_TILT };

  ASSERT_TRUE(IslandCamPointFaces(&point, 0x2E3));
}

UTEST(islandcam, a_point_turned_away_from_the_spot_doesnt_face_it) {
  zone_path_point point = { .rot_x = 0x100, .rot_y = MAP_TILT };

  ASSERT_FALSE(IslandCamPointFaces(&point, 0x2E3));
}

UTEST(islandcam, a_point_tilted_as_the_spot_is_turned_but_turned_away_doesnt_face_it) {
  zone_path_point point = { .rot_x = 0, .rot_y = 0x2E3 };

  ASSERT_FALSE(IslandCamPointFaces(&point, 0x2E3));
}

UTEST(islandcam, a_point_turned_just_inside_the_facing_range_faces_the_spot) {
  zone_path_point point = { .rot_x = 0x300 - (ISLAND_CAM_FACING - 1) };

  ASSERT_TRUE(IslandCamPointFaces(&point, 0x300));
}

UTEST(islandcam, a_point_turned_by_the_facing_range_doesnt_face_the_spot) {
  zone_path_point point = { .rot_x = 0x300 - ISLAND_CAM_FACING };

  ASSERT_FALSE(IslandCamPointFaces(&point, 0x300));
}

UTEST(islandcam, a_point_faces_a_spot_across_a_full_turn) {
  zone_path_point point = { .rot_x = -0x10 };

  ASSERT_TRUE(IslandCamPointFaces(&point, 0x5));
}

UTEST(islandcam, a_points_turn_about_the_island_is_its_rot_x) {
  zone_path_point point = { .rot_x = 0x2E0, .rot_y = MAP_TILT };

  ASSERT_EQ(0x2E0, IslandCamPointTurn(&point));
}
