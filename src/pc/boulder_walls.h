#ifndef _PC_BOULDER_WALLS_H_
#define _PC_BOULDER_WALLS_H_

#include <vector>
#include "geom.h"
#include "formats/wgeo.h"

/*
 * the walls the boulder levels are missing (pc). their own camera only looks
 * back at the player, so a pit has no far wall and its round pillars no back:
 * seen from a player's look they're holes. both are made from the walls there
 */
typedef struct {
  vec corners[3]; /* in the level */
  rgb8 colors[3];
  wgeo_texinfo texture;
  eid_t texture_page;
} level_polygon;

typedef std::vector<level_polygon> level_polygons;

typedef struct {
  vec middle; /* of its top */
  int32_t radius;
} boulder_pillar;

extern level_polygons BoulderPillarBack(const boulder_pillar *pillar, const level_polygons &level);

#endif /* _PC_BOULDER_WALLS_H_ */
