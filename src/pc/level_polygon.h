#ifndef _PC_LEVEL_POLYGON_H_
#define _PC_LEVEL_POLYGON_H_

#include <vector>
#include "geom.h"
#include "formats/wgeo.h"

/* a world's polygons read out on their own, and packed into a world made at run time */
typedef struct {
  vec corners[3]; /* in the level */
  rgb8 colors[3];
  wgeo_texinfo texture;
  eid_t texture_page;
} level_polygon;

typedef std::vector<level_polygon> level_polygons;

typedef struct {
  std::vector<uint32_t> header; /* a wgeo_header, then its textures */
  std::vector<wgeo_polygon> polygons;
  std::vector<wgeo_vertex> vertices;
} made_world;

static inline wgeo_header *MadeWorldHeader(made_world *world) {
  return reinterpret_cast<wgeo_header*>(world->header.data());
}

extern level_polygon LevelPolygonOf(
  const wgeo_header *header, const wgeo_vertex *vertices, const wgeo_polygon *polygon);
extern made_world MadeWorldOf(const level_polygons &polygons);

#endif /* _PC_LEVEL_POLYGON_H_ */
