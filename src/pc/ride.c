#include <string.h>
#include <stdlib.h>
#include "ride.h"
#include "math.h"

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

static int Lower(const svtx_frame *frame, int lowest, uint16_t offset) {
  int idx;

  idx = VertexIdx(offset);
  if (frame->vertices[idx].y < frame->vertices[lowest].y) { return idx; }
  return lowest;
}

/* of the vertices a polygon uses: a model can have some no polygon does */
static int LowestVertex(const svtx_frame *frame, const tgeo_polygon *polys, uint32_t poly_count) {
  uint32_t i;
  int lowest;

  lowest = VertexIdx(polys[0].a_idx);
  for (i=0;i<poly_count;i++) {
    lowest = Lower(frame, lowest, polys[i].a_idx);
    lowest = Lower(frame, lowest, polys[i].b_idx);
    lowest = Lower(frame, lowest, polys[i].c_idx);
  }
  return lowest;
}

static void CopyFrame(const svtx_frame *from, svtx_frame *to) {
  memcpy(to, from, sizeof(svtx_frame) + from->length*sizeof(svtx_vertex));
}

/* the hog's feet are the model's lowest point in its animation's first frame (crash dips below
   them in a few later ones); its polygons, folded to one point, draw nothing */
int RideRiderFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, svtx_frame *rider) {
  static pieces p;
  int idx, hog, fold_to;

  if (ridden->length > RIDE_MAX_VERTICES || first->length != ridden->length || !poly_count) { return 0; }
  CopyFrame(ridden, rider);
  FindPieces(&p, polys, poly_count, ridden->length);
  hog = Root(&p, LowestVertex(first, polys, poly_count));
  fold_to = LowestVertex(ridden, polys, poly_count);
  for (idx=0;idx<(int)ridden->length;idx++) {
    if (Root(&p, idx) == hog)
      rider->vertices[idx] = ridden->vertices[fold_to];
  }
  rider->y += RIDE_SEAT_Y;
  rider->z += RIDE_SEAT_Z;
  return 1;
}

typedef struct {
  int32_t x, y, z;
  int32_t normal_y, normal_z;
} posed_vertex;

static int32_t Clamp(int32_t v, int32_t lo, int32_t hi) {
  if (v < lo) { return lo; }
  if (v > hi) { return hi; }
  return v;
}

/* pitches him forward by angle about a line across him at pivot_y, pivot_z */
static void Pitch(posed_vertex *v, int32_t pivot_y, int32_t pivot_z, int32_t angle) {
  int32_t dy, dz, sin, cos, ny, nz;

  sin = msin(angle);
  cos = mcos(angle);
  dy = v->y - pivot_y;
  dz = v->z - pivot_z;
  v->y = pivot_y + ((dy*cos - dz*sin) >> 12);
  v->z = pivot_z + ((dz*cos + dy*sin) >> 12);
  ny = v->normal_y;
  nz = v->normal_z;
  v->normal_y = (ny*cos - nz*sin) >> 12;
  v->normal_z = (nz*cos + ny*sin) >> 12;
}

static int IsLeg(posed_vertex *v) {
  return v->y < RIDE_HIP_Y;
}

static int IsArm(posed_vertex *v) {
  return abs(v->x - RIDE_MIDDLE_X) > RIDE_ARM_X && v->y < RIDE_ARM_TOP_Y;
}

/* each leg swings forward as the arm on its side swings back */
static void Run(posed_vertex *v, uint32_t phase) {
  int32_t swing;

  swing = (msin(phase) * RIDE_STRIDE) >> 12;
  if (v->x < RIDE_MIDDLE_X)
    swing = -swing;
  if (IsLeg(v))
    Pitch(v, RIDE_HIP_Y, 0, swing);
  else if (IsArm(v))
    Pitch(v, RIDE_SHOULDER_Y, 0, -swing);
  Pitch(v, 0, 0, RIDE_LEAN);
}

static uint8_t VertexByte(int32_t pos, int32_t frame_pos) {
  return Clamp(pos - (frame_pos - 128), 0, 255);
}

int RideMountFrame(const svtx_frame *standing, uint32_t phase, svtx_frame *mount) {
  const svtx_vertex *from;
  svtx_vertex *to;
  posed_vertex v;
  int idx;

  if (standing->length > RIDE_MAX_VERTICES) { return 0; }
  CopyFrame(standing, mount);
  for (idx=0;idx<(int)standing->length;idx++) {
    from = &standing->vertices[idx];
    to = &mount->vertices[idx];
    v.x = standing->x - 128 + from->x;
    v.y = standing->y - 128 + from->y;
    v.z = standing->z - 128 + from->z;
    v.normal_y = from->normal_y;
    v.normal_z = from->normal_z;
    Run(&v, phase);
    to->y = VertexByte(v.y, mount->y);
    to->z = VertexByte(v.z, mount->z);
    to->normal_y = Clamp(v.normal_y, -128, 127);
    to->normal_z = Clamp(v.normal_z, -128, 127);
  }
  return 1;
}

#define TEXTURE_PAGE_TYPE 1

static entry *PageEntry(page *pg, eid_t eid) {
  entry *en;
  uint32_t i, offset;

  for (i=0;i<pg->entry_count && i<PAGE_ENTRIES_MAX;i++) {
    offset = pg->entry_offsets[i];
    if (offset + sizeof(entry) > PAGE_SIZE) { continue; }
    en = (entry*)((uint8_t*)pg + offset);
    if (en->eid == eid) { return en; }
  }
  return 0;
}

entry *RideFindEntry(uint8_t *pages, size_t size, eid_t eid) {
  page *pg;
  entry *en;
  size_t at;

  for (at=0;at+PAGE_SIZE<=size;at+=PAGE_SIZE) {
    pg = (page*)&pages[at];
    if (pg->magic != MAGIC_PAGE || pg->type == TEXTURE_PAGE_TYPE) { continue; }
    if ((en = PageEntry(pg, eid))) { return en; }
  }
  return 0;
}

int RideRunFrame(int hog_frame_idx, int hog_frame_count, int run_frame_count) {
  return (hog_frame_idx * run_frame_count) / hog_frame_count;
}
