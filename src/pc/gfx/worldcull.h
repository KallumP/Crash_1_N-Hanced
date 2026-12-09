#ifndef _PC_GFX_WORLDCULL_H_
#define _PC_GFX_WORLDCULL_H_

#include "geom.h"

/*
 * whether a world polygon with these screen corners isn't drawn (pc). the
 * game draws world polygons from both sides, which the original levels' sort
 * lists are made for. a custom level's builder keeps only faces facing out of
 * its map, and seen from behind, one hanging down from an edge, such as a
 * shore's far wall, would be drawn over the floor in front of it: so in custom
 * levels a polygon seen from behind (or edge on) isn't drawn. its front goes
 * anticlockwise on screen (y down). the builder marks as two sided the pieces
 * it takes from the original levels' maps (the end pad's base, a rolling
 * stone's track), which are wound either way: those are drawn from behind too
 */
static inline int WorldPolygonCulled(vec *v, int custom_level, int two_sided) {
  int32_t ndot;

  if (!custom_level || two_sided) { return 0; }
  ndot = (v[0].x*v[1].y) + (v[1].x*v[2].y) + (v[2].x*v[0].y)
       - (v[0].x*v[2].y) - (v[1].x*v[0].y) - (v[2].x*v[1].y);
  return ndot >= 0;
}

#endif /* _PC_GFX_WORLDCULL_H_ */
