#include "utest.h"
#include "pc/gfx/worldcull.h"

static void set(vec *v, int32_t x, int32_t y) {
  v->x = x; v->y = y; v->z = 1000;
}

/* a polygon going anticlockwise on screen (y down), as its front does */
static void front(vec *v) {
  set(&v[0], 0, 0); set(&v[1], 0, 100); set(&v[2], 100, 0);
}

/* the same polygon seen from behind: clockwise on screen */
static void back(vec *v) {
  set(&v[0], 0, 0); set(&v[1], 100, 0); set(&v[2], 0, 100);
}

UTEST(worldcull, a_custom_levels_polygon_seen_from_the_front_is_drawn) {
  vec v[3];

  front(v);
  ASSERT_FALSE(WorldPolygonCulled(v, 1));
}

UTEST(worldcull, a_custom_levels_polygon_seen_from_behind_is_not_drawn) {
  vec v[3];

  back(v);
  ASSERT_TRUE(WorldPolygonCulled(v, 1));
}

UTEST(worldcull, a_custom_levels_polygon_seen_edge_on_is_not_drawn) {
  vec v[3];

  set(&v[0], 0, 0); set(&v[1], 50, 50); set(&v[2], 100, 100);
  ASSERT_TRUE(WorldPolygonCulled(v, 1));
}

UTEST(worldcull, a_custom_levels_polygon_is_one_sided) {
  ASSERT_TRUE(WorldPolygonIsOneSided(1, 0));
}

UTEST(worldcull, a_custom_levels_polygon_marked_two_sided_is_not_one_sided) {
  ASSERT_FALSE(WorldPolygonIsOneSided(1, 1));
}

UTEST(worldcull, an_original_levels_polygon_is_not_one_sided) {
  ASSERT_FALSE(WorldPolygonIsOneSided(0, 0));
}

UTEST(worldcull, an_original_levels_polygon_seen_from_behind_is_drawn) {
  vec v[3];

  back(v);
  ASSERT_FALSE(WorldPolygonCulled(v, 0));
}
