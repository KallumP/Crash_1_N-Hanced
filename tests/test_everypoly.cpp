#include "utest.h"
#include "pc/gfx/everypoly.h"

UTEST(everypoly, every_polygon_of_every_world_is_listed) {
  const uint32_t poly_counts[2] = { 2, 3 };
  poly_id ids[EVERY_POLYGON_IDS_MAX];

  ASSERT_EQ(5, EveryPolygonIds(poly_counts, 2, ids));
}

UTEST(everypoly, an_id_is_its_polygons_place_in_its_world) {
  const uint32_t poly_counts[2] = { 2, 3 };
  poly_id ids[EVERY_POLYGON_IDS_MAX];

  EveryPolygonIds(poly_counts, 2, ids);
  ASSERT_EQ(1, (int)ids[4].world_idx);
  ASSERT_EQ(2, (int)ids[4].poly_idx);
}

UTEST(everypoly, a_world_with_no_polygons_adds_none) {
  const uint32_t poly_counts[3] = { 2, 0, 1 };
  poly_id ids[EVERY_POLYGON_IDS_MAX];

  EveryPolygonIds(poly_counts, 3, ids);
  ASSERT_EQ(2, (int)ids[2].world_idx);
}
