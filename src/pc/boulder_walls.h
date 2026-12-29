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

/* an edge of the path where a pit starts or ends: it runs across the path, at one z */
typedef struct {
  int32_t z;
  int32_t left;
  int32_t right;
  int32_t y; /* about: it's uneven */
} boulder_lip;

typedef struct {
  boulder_lip copied_lip; /* a near one with a whole wall under it, its own or another pit's */
  boulder_lip near_lip;
  boulder_lip far_lip;
} boulder_pit;

/* a lip's texture is see-through along its ragged edge, so a wall's top is this far under it */
#define BOULDER_LIP_OVERHANG 48

extern level_polygons BoulderPitFarWall(const boulder_pit *pit, const level_polygons &level);

/*
 * its side walls go only as deep as the level's own camera sees, and are missing where
 * the path steps across: these are whole ones, just behind them and in the gaps
 */
#define BOULDER_SIDE_BEHIND 16
extern level_polygons BoulderPitSides(
  const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, const level_polygons &level);
extern level_polygons BoulderPillarBack(const boulder_pillar *pillar, const level_polygons &level);

/* none in any other level */
extern const std::vector<boulder_pit> &BoulderPits(lid_t lid);
extern const std::vector<boulder_pillar> &BoulderPillars(lid_t lid);

/* polygons as a world of the level's own (formats/wgeo.h), to be drawn as those are */
typedef struct {
  std::vector<uint32_t> header; /* a wgeo_header, then its textures */
  std::vector<wgeo_polygon> polygons;
  std::vector<wgeo_vertex> vertices;
} boulder_world;

static inline wgeo_header *BoulderWorldHeader(boulder_world *world) {
  return reinterpret_cast<wgeo_header*>(world->header.data());
}

extern boulder_world BoulderWorldOf(const level_polygons &polygons);

#endif /* _PC_BOULDER_WALLS_H_ */
