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
  ASSERT_FALSE(WorldPolygonCulled(v, 1, 0, 0));
}

UTEST(worldcull, a_custom_levels_polygon_seen_from_behind_is_not_drawn) {
  vec v[3];

  back(v);
  ASSERT_TRUE(WorldPolygonCulled(v, 1, 0, 0));
}

UTEST(worldcull, a_custom_levels_polygon_seen_edge_on_is_not_drawn) {
  vec v[3];

  set(&v[0], 0, 0); set(&v[1], 50, 50); set(&v[2], 100, 100);
  ASSERT_TRUE(WorldPolygonCulled(v, 1, 0, 0));
}

UTEST(worldcull, a_custom_levels_two_sided_polygon_seen_from_behind_is_drawn) {
  vec v[3];

  back(v);
  ASSERT_FALSE(WorldPolygonCulled(v, 1, 1, 0));
}

UTEST(worldcull, a_custom_levels_polygon_seen_from_behind_by_a_players_eyes_is_drawn) {
  vec v[3];

  back(v);
  ASSERT_FALSE(WorldPolygonCulled(v, 1, 0, 1));
}

UTEST(worldcull, an_original_levels_polygon_seen_from_behind_is_drawn) {
  vec v[3];

  back(v);
  ASSERT_FALSE(WorldPolygonCulled(v, 0, 0, 0));
}

/* seen from a player's eyes (nearclip.h) a polygon right beside them reaches far off the screen */
UTEST(worldcull, a_polygon_reaching_far_off_the_screen_seen_from_the_front_is_drawn) {
  vec v[3];

  set(&v[0], 0, 0); set(&v[1], 0, 60000); set(&v[2], 60000, 0);
  ASSERT_FALSE(WorldPolygonCulled(v, 1, 0, 0));
}
