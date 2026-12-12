#include "mapfollow.h"

void MapTrailReset(map_trail *trail) {
  trail->newest = 0;
  trail->count = 0;
}

static int SameSpot(vec *a, vec *b) {
  return a->x == b->x && a->y == b->y && a->z == b->z;
}

void MapTrailRecord(map_trail *trail, vec *trans, ang *rot) {
  map_trail_spot *spot;

  if (trail->count && SameSpot(&trail->spots[trail->newest].trans, trans)) { return; }
  if (trail->count)
    trail->newest = (trail->newest + 1) % MAP_TRAIL_LENGTH;
  if (trail->count < MAP_TRAIL_LENGTH)
    trail->count++;
  spot = &trail->spots[trail->newest];
  spot->trans = *trans;
  spot->rot = *rot;
}

map_trail_spot *MapTrailBehind(map_trail *trail, uint32_t distance) {
  return &trail->spots[trail->newest];
}
