#include <string.h>
#include "ride.h"

typedef struct {
  int root[RIDE_MAX_VERTICES];
} pieces;

static int VertexIdx(uint16_t offset) {
  return offset / sizeof(svtx_vertex);
}

static int Root(pieces *p, int idx) {
  while (p->root[idx] != idx)
    idx = p->root[idx] = p->root[p->root[idx]];
  return idx;
}

static void Join(pieces *p, int a, int b) {
  p->root[Root(p, a)] = Root(p, b);
}

/* vertices joined by polygons share a piece: the hog is one, crash and each of his shoes others */
static void FindPieces(pieces *p, const tgeo_polygon *polys, uint32_t poly_count, int vertex_count) {
  uint32_t i;
  int idx;

  for (idx=0;idx<vertex_count;idx++)
    p->root[idx] = idx;
  for (i=0;i<poly_count;i++) {
    Join(p, VertexIdx(polys[i].a_idx), VertexIdx(polys[i].b_idx));
    Join(p, VertexIdx(polys[i].a_idx), VertexIdx(polys[i].c_idx));
  }
}

static int LowestVertex(const svtx_frame *frame) {
  int idx, lowest;

  lowest = 0;
  for (idx=1;idx<(int)frame->length;idx++) {
    if (frame->vertices[idx].y < frame->vertices[lowest].y)
      lowest = idx;
  }
  return lowest;
}

static void CopyFrame(const svtx_frame *from, svtx_frame *to) {
  memcpy(to, from, sizeof(svtx_frame) + from->length*sizeof(svtx_vertex));
}

/* the hog's feet are the model's lowest point; its polygons, folded to that point, draw nothing */
int RideRiderFrame(const svtx_frame *ridden, const tgeo_polygon *polys, uint32_t poly_count,
  svtx_frame *rider) {
  static pieces p;
  int idx, lowest, hog;

  if (ridden->length > RIDE_MAX_VERTICES) { return 0; }
  CopyFrame(ridden, rider);
  FindPieces(&p, polys, poly_count, ridden->length);
  lowest = LowestVertex(ridden);
  hog = Root(&p, lowest);
  for (idx=0;idx<(int)ridden->length;idx++) {
    if (Root(&p, idx) == hog)
      rider->vertices[idx] = ridden->vertices[lowest];
  }
  rider->y += RIDE_SEAT_Y;
  rider->z += RIDE_SEAT_Z;
  return 1;
}

int RideMountFrame(const svtx_frame *standing, uint32_t phase, svtx_frame *mount) {
  return 0;
}
