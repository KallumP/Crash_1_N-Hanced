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

#define OT_FAR 1888 /* what the first person view's 320 projection makes it: 0x800 - 320/2 */

UTEST(everypoly, a_nearer_polygon_is_further_forward_in_the_draw_order) {
  ASSERT_GT(EveryPolygonOtIndex(OT_FAR, 3 * 1000), EveryPolygonOtIndex(OT_FAR, 3 * 2000));
}

UTEST(everypoly, a_polygons_place_in_the_draw_order_is_a_32nd_of_its_corners_depths_from_the_front) {
  ASSERT_EQ(OT_FAR - 100, EveryPolygonOtIndex(OT_FAR, 3200));
}

UTEST(everypoly, a_polygon_however_far_off_is_in_front_of_the_backdrop) {
  ASSERT_GT(EveryPolygonOtIndex(OT_FAR, 3 * 200000), EVERY_POLYGON_OT_BACK);
}

UTEST(everypoly, a_polygon_at_the_eye_is_no_further_forward_than_the_draw_orders_front) {
  ASSERT_EQ(EVERY_POLYGON_OT_FRONT, EveryPolygonOtIndex(EVERY_POLYGON_OT_FRONT + 1, 0));
}
