#include "mapfollow.h"

void MapTrailReset(map_trail *trail) {
  trail->newest = 0;
  trail->count = 0;
}

void MapTrailRecord(map_trail *trail, vec *trans, ang *rot) {
}
