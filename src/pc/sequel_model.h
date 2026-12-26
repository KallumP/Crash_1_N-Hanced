#ifndef _PC_SEQUEL_MODEL_H_
#define _PC_SEQUEL_MODEL_H_

#include "common.h"
#include "ns.h"

/*
 * a crash 2 or 3 model (an entry of type 2, as its level's pages hold it): its triangles packed into strips, each
 * corner with a colour of its own list and a texture of its own, its frames' vertices perhaps compressed by it
 */
/* a word at a byte offset of data, however it's aligned */
static inline int32_t SequelRead32(const uint8_t *data, size_t offset) {
  int32_t value;

  memcpy(&value, data + offset, sizeof(value));
  return value;
}

static inline uint16_t SequelRead16(const uint8_t *data, size_t offset) {
  uint16_t value;

  memcpy(&value, data + offset, sizeof(value));
  return value;
}

#define SEQUEL_MODEL_TYPE      2
#define SEQUEL_MODEL_PAGES_MAX 8
#define SEQUEL_NO_TEXTURE      -1

typedef struct {
  int32_t scale[3];
  eid_t pages[SEQUEL_MODEL_PAGES_MAX]; /* its texture pages, which its textures number */
  int page_count;
  int vertex_count;           /* its own vertices, as its triangles number them */
  int special_count;          /* vertices its compressed frames keep before its own, unused by its triangles */
  const uint32_t *polys;      /* its triangles' strips, and colour changes */
  int poly_count;
  const uint8_t *colours;     /* red, green, blue and a spare byte each */
  int colour_count;
  const uint8_t *textures;    /* SEQUEL_TEXTURE_SIZE each */
  int texture_count;
  const int32_t *animated;    /* textures that change over time, or by distance */
  int animated_count;
  const uint32_t *positions;  /* how each vertex is compressed in its frames; 0 if they aren't */
  int position_count;
} sequel_model;

#define SEQUEL_TEXTURE_SIZE 12

/* a triangle: each corner's vertex, colour and point of its texture, in the order it's drawn */
typedef struct {
  int vertices[3];
  int colours[3];
  int uv_points[3];
  int texture;   /* in its model's list, or SEQUEL_NO_TEXTURE */
  int two_sided;
} sequel_triangle;

/*
 * an animation (an entry of type 1) is a frame an item: its vertices, in its model's units, about the frame's offset
 * (a quarter unit each). crash 2's frames name their model; crash 3's, whose vertices are 8 units each, don't
 */
#define SEQUEL_ANIM_TYPE 1

typedef struct {
  uint8_t x, y, z;
} sequel_vertex;

extern int SequelReadModel(const entry *en, size_t room, sequel_model *model);
extern eid_t SequelFrameModel(const uint8_t *frame, size_t size);
extern int SequelFrameVertices(const uint8_t *frame, size_t size, int game, const sequel_model *model,
  int16_t offset[3], sequel_vertex *vertices, int most);
extern int SequelTriangles(const sequel_model *model, sequel_triangle *tris, int most);

#endif /* _PC_SEQUEL_MODEL_H_ */
