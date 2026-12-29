#include <vector>
#include "utest.h"
#include "pc/gfx/glprim.h"
#include "pc/gfx/shadow_order.h"

#define SHADOW (GL_PRIM_DEPTH | GL_PRIM_SHADOW_ON_FLOOR)
#define MODEL  GL_PRIM_DEPTH
#define FLOOR  GL_PRIM_LEVEL

/* a triangle on screen from left to left + 100, from near to far deep, told apart by its texture */
static poly3i Tri(int id, int flags, int left, int near, int far) {
  poly3i tri = {};

  tri.texid = id;
  tri.flags = flags;
  tri.verts[0] = { left, 0, near };
  tri.verts[1] = { left + 100, 0, near };
  tri.verts[2] = { left, 100, far };
  return tri;
}

static std::vector<int> OrderOf(std::vector<poly3i> tris) {
  std::vector<int> ids;

  ShadowsAfterTheirFloor(tris.data(), tris.size());
  for (const poly3i &tri : tris) { ids.push_back(tri.texid); }
  return ids;
}

UTEST(shadow_order, a_shadow_is_drawn_after_the_floor_reaching_under_it) {
  ASSERT_TRUE(OrderOf({ Tri(1, SHADOW, 0, 1000, 1100), Tri(2, FLOOR, 0, 500, 1200) }) == std::vector<int>({ 2, 1 }));
}

UTEST(shadow_order, a_shadow_is_drawn_before_a_floor_nearer_than_it) {
  ASSERT_TRUE(OrderOf({ Tri(1, SHADOW, 0, 1000, 1100), Tri(2, FLOOR, 0, 500, 900) }) == std::vector<int>({ 1, 2 }));
}

UTEST(shadow_order, a_shadow_is_drawn_before_a_floor_beside_it) {
  ASSERT_TRUE(OrderOf({ Tri(1, SHADOW, 0, 1000, 1100), Tri(2, FLOOR, 200, 500, 1200) }) == std::vector<int>({ 1, 2 }));
}

UTEST(shadow_order, a_shadow_is_drawn_before_a_model_after_it) {
  ASSERT_TRUE(OrderOf({ Tri(1, SHADOW, 0, 1000, 1100), Tri(2, MODEL, 0, 500, 1200) }) == std::vector<int>({ 1, 2 }));
}

UTEST(shadow_order, a_shadow_is_drawn_straight_after_its_last_floor) {
  ASSERT_TRUE(OrderOf({ Tri(1, SHADOW, 0, 1000, 1100), Tri(2, FLOOR, 0, 500, 1200), Tri(3, FLOOR, 0, 400, 1200),
    Tri(4, MODEL, 0, 300, 400) }) == std::vector<int>({ 2, 3, 1, 4 }));
}

UTEST(shadow_order, a_shadows_triangles_stay_together) {
  /* the floor is under the first of them only */
  ASSERT_TRUE(OrderOf({ Tri(1, SHADOW, 0, 1000, 1100), Tri(2, SHADOW, 100, 1000, 1100),
    Tri(3, FLOOR, -50, 500, 1200) }) == std::vector<int>({ 3, 1, 2 }));
}

UTEST(shadow_order, two_shadows_after_one_floor_keep_their_order) {
  ASSERT_TRUE(OrderOf({ Tri(1, SHADOW, 0, 1000, 1100), Tri(2, MODEL, 0, 900, 950), Tri(3, SHADOW, 0, 1000, 1100),
    Tri(4, FLOOR, 0, 500, 1200) }) == std::vector<int>({ 2, 4, 1, 3 }));
}
