#include <algorithm>
#include "glprim.h"
#include "shadow_order.h"

/* on screen, and how deep */
typedef struct {
  int32_t left, right, top, bottom;
  int32_t nearest, farthest;
} tri_extent;

static tri_extent ExtentOf(const poly3i *tris, const poly3i *end) {
  tri_extent extent = { INT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN };

  for (;tris<end;tris++) {
    for (const vec &vert : tris->verts) {
      extent.left = std::min(extent.left, vert.x);
      extent.right = std::max(extent.right, vert.x);
      extent.top = std::min(extent.top, vert.y);
      extent.bottom = std::max(extent.bottom, vert.y);
      extent.nearest = std::min(extent.nearest, vert.z);
      extent.farthest = std::max(extent.farthest, vert.z);
    }
  }
  return extent;
}

static bool ReachesUnder(const poly3i &tri, const tri_extent &shadow) {
  if (!(tri.flags & GL_PRIM_LEVEL)) { return false; }
  const tri_extent floor = ExtentOf(&tri, &tri + 1);
  return floor.farthest >= shadow.nearest
    && floor.left < shadow.right && floor.right > shadow.left
    && floor.top < shadow.bottom && floor.bottom > shadow.top;
}

static bool IsShadow(const poly3i &tri) {
  return (tri.flags & GL_PRIM_SHADOW_ON_FLOOR) != 0;
}

static void MoveAfterItsFloor(poly3i *shadow, poly3i *shadow_end, poly3i *end) {
  const tri_extent extent = ExtentOf(shadow, shadow_end);

  for (poly3i *tri=end;tri-->shadow_end;) {
    if (ReachesUnder(*tri, extent)) {
      std::rotate(shadow, shadow_end, tri + 1);
      return;
    }
  }
}

/* the last shadow first, so one moved after the same floor goes before it */
void ShadowsAfterTheirFloor(poly3i *tris, int count) {
  for (int last=count;last-->0;) {
    if (!IsShadow(tris[last])) { continue; }
    int first = last;
    while (first > 0 && IsShadow(tris[first - 1])) { first--; }
    MoveAfterItsFloor(tris + first, tris + last + 1, tris + count);
    last = first;
  }
}
