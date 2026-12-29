#ifndef _PC_BOULDER_WALLS_H_
#define _PC_BOULDER_WALLS_H_

#include <vector>
#include "boulder_pits_and_pillars.h"
#include "level_polygon.h"

/*
 * the boulder levels' own camera only looks back at the player, so the walls facing away
 * from it are missing: these are made by copying ones that are there
 */

/* all the polygons above one line on the ground */
typedef struct {
  vec tops[2]; /* at the line's ends, the nearer the level's start first */
  int32_t bottom;
  int64_t facing; /* a pit's left side's is below 0, and its right side's above */
} upright_wall;

typedef struct {
  level_polygons polygons;
  std::vector<upright_wall> walls;
} boulder_level;

typedef struct {
  level_polygons far_wall;
  level_polygons sides;
} boulder_pit_walls;

/* a lip's edge is see-through in places, so the far wall's top is this far back (z) under it */
#define BOULDER_LIP_OVERHANG 48
/* the level's own side walls stop as deep as its camera sees: whole ones go this far behind them */
#define BOULDER_SIDE_BEHIND  16

extern boulder_level BoulderLevelOf(const level_polygons &polygons);
extern boulder_pit_walls BoulderPitWalls(
  const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, const boulder_level &level);
extern level_polygons BoulderPillarBack(const boulder_pillar *pillar, const level_polygons &level);
extern std::vector<made_world> BoulderMissingWalls(lid_t lid, const level_polygons &polygons);

#endif /* _PC_BOULDER_WALLS_H_ */
