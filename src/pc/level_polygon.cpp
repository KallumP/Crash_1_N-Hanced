#include "level_polygon.h"
#include <cmath>

/* a world's vertices are in steps of 8, from its own position */
#define VERTEX_STEP   8
#define TEXTURE_WORDS (sizeof(wgeo_texinfo) / sizeof(uint32_t))

level_polygon LevelPolygonOf(
    const wgeo_header *header, const wgeo_vertex *vertices, const wgeo_polygon *polygon) {
  const uint32_t *texture_words = reinterpret_cast<const uint32_t*>(header->texinfos);
  const wgeo_vertex *polygons_vertices[3] = {
    &vertices[polygon->a_idx], &vertices[polygon->b_idx], &vertices[polygon->c_idx]
  };
  level_polygon read;

  for (int i=0;i<3;i++) {
    const wgeo_vertex *vertex = polygons_vertices[i];
    read.corners[i] = WorldVertexPosition(vertex);
    read.corners[i].x += header->trans_x;
    read.corners[i].y += header->trans_y;
    read.corners[i].z += header->trans_z;
    read.colors[i].r = vertex->r;
    read.colors[i].g = vertex->g;
    read.colors[i].b = vertex->b;
  }
  read.texture = *reinterpret_cast<const wgeo_texinfo*>(&texture_words[polygon->tinf_idx]);
  read.texture_page = header->tpags[polygon->tpag_idx];
  return read;
}

static int32_t InSteps(int32_t length) {
  return (int32_t)std::lround((double)length / VERTEX_STEP);
}

static wgeo_vertex VertexAt(const wgeo_header *header, const vec &corner, const rgb8 &color) {
  wgeo_vertex vertex = { 0 };
  int32_t z;

  z = InSteps(corner.z - header->trans_z);
  vertex.r = color.r;
  vertex.g = color.g;
  vertex.b = color.b;
  vertex.x = InSteps(corner.x - header->trans_x);
  vertex.y = InSteps(corner.y - header->trans_y);
  vertex.z8 = z & 0xFF;
  vertex.z2 = (z >> 8) & 3;
  vertex.z3 = z >> 10;
  return vertex;
}

/* unchecked: a world holds 8 pages, and a made wall uses only a few */
static int TexturePageIndex(wgeo_header *header, eid_t texture_page) {
  uint32_t i;

  for (i=0;i<header->tpag_count;i++) {
    if (header->tpags[i] == texture_page) { return i; }
  }
  header->tpags[header->tpag_count] = texture_page;
  return header->tpag_count++;
}

static void AddToWorld(made_world *world, const level_polygon &polygon) {
  wgeo_header *header;
  wgeo_polygon packed = { 0 };

  header = MadeWorldHeader(world);
  packed.a_idx = header->vert_count;
  packed.b_idx = header->vert_count + 1;
  packed.c_idx = header->vert_count + 2;
  packed.tinf_idx = header->poly_count * TEXTURE_WORDS;
  packed.tpag_idx = TexturePageIndex(header, polygon.texture_page);
  for (int i=0;i<3;i++)
    world->vertices.push_back(VertexAt(header, polygon.corners[i], polygon.colors[i]));
  world->polygons.push_back(packed);
  header->texinfos[header->texinfo_count++] = polygon.texture;
  header->vert_count += 3;
  header->poly_count++;
}

made_world MadeWorldOf(const level_polygons &polygons) {
  made_world world;
  wgeo_header *header;

  world.header.resize(sizeof(wgeo_header) / sizeof(uint32_t) + polygons.size() * TEXTURE_WORDS);
  if (polygons.empty()) { return world; }
  header = MadeWorldHeader(&world);
  header->trans_x = polygons[0].corners[0].x;
  header->trans_y = polygons[0].corners[0].y;
  header->trans_z = polygons[0].corners[0].z;
  for (const level_polygon &polygon : polygons)
    AddToWorld(&world, polygon);
  return world;
}
