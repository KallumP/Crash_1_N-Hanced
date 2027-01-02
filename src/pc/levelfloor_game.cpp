#include "levelfloor.h"
#include "level.h"
#include "solid.h"

#define FLOOR_BELOW    0x8000     /* how far under a spot still counts as its floor: a third of a box */
#define FLOOR_ABOVE    62500      /* and how far over it: the step up the game lets crash land on */

extern entry *cur_zone;
extern bound test_bound_surface; /* the sliver of crash the game finds his floor with */

static zone_query floor_query;

/* pits, water and the like aren't floor to start on */
static int SkipHazardNode(gool_object *obj, uint32_t node) {
  return 1;
}

/* whether there's level floor at a place, and its height: boxes and platforms don't count */
int LevelFloorAt(const vec *place, int32_t *floor_height) {
  zone_query_summary found;
  vec at;
  bound feet;

  if (!cur_zone) { return 0; }
  at = *place;
  ZoneQueryOctrees(&at, 0, &floor_query);
  GoolCalcBound(&test_bound_surface, &at, &feet);
  feet.p1.y -= FLOOR_BELOW;
  FindFloorY(0, &floor_query, &floor_query.nodes_bound, &feet, at.y + FLOOR_ABOVE,
    &found, LEVEL_NO_FLOOR, SkipHazardNode);
  return LevelFloorPick(found.floor_nodes_y, found.solid_nodes_y, floor_height);
}
