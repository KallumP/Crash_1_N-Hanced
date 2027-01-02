#ifndef _PC_LEVELFLOOR_H_
#define _PC_LEVELFLOOR_H_

#include "common.h"
#include "geom.h"

#define LEVEL_NO_FLOOR -999999999 /* the game's own floor search's "nothing there" */

extern int LevelFloorPick(int32_t floor_nodes_y, int32_t solid_nodes_y, int32_t *floor_height);
extern int LevelFloorAt(const vec *place, int32_t *floor_height);

#endif /* _PC_LEVELFLOOR_H_ */
