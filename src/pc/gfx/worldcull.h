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
 * stone's track), which are wound either way: those are drawn from behind too.
 * so is every polygon seen from a player's eyes (firstperson.h): depth hides
 * what's behind another there, and a shape left open on the side the game's
 * camera never sees, such as a tree's crown from below, would be seen through
 */
static inline int64_t WorldCullCross(const vec *a, const vec *b) {
  return (int64_t)a->x*b->y - (int64_t)b->x*a->y;
}

static inline int WorldPolygonCulled(
  vec *v, int custom_level, int two_sided, int seen_from_a_players_eyes) {
  /* seen from a player's eyes (nearclip.h) corners are far off the screen: past 32 bits */
  int64_t ndot;

  if (!custom_level || two_sided || seen_from_a_players_eyes) { return 0; }
  ndot = WorldCullCross(&v[0], &v[1])
    + WorldCullCross(&v[1], &v[2])
    + WorldCullCross(&v[2], &v[0]);
  return ndot >= 0;
}

#endif /* _PC_GFX_WORLDCULL_H_ */
