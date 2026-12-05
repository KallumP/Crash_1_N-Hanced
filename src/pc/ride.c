#include <string.h>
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
   them in a few later ones) */
static int HogPiece(pieces *p, const svtx_frame *first, const tgeo_polygon *polys, uint32_t poly_count) {
  FindPieces(p, polys, poly_count, first->length);
  return Root(p, LowestVertex(first, polys, poly_count));
}

static int Copyable(const svtx_frame *ridden, const svtx_frame *first, uint32_t poly_count) {
  return ridden->length <= RIDE_MAX_VERTICES && first->length == ridden->length && poly_count;
}

void RideLift(uint32_t seat_share, int32_t *y, int32_t *z) {
  *y += (RIDE_SEAT_Y * (int32_t)seat_share) / RIDE_SEATED;
  *z += (RIDE_SEAT_Z * (int32_t)seat_share) / RIDE_SEATED;
}

/* the hog's polygons, folded to one point, draw nothing */
int RideRiderFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, uint32_t seat_share, svtx_frame *rider) {
  static pieces p;
  int idx, hog, fold_to;

  if (!Copyable(ridden, first, poly_count)) { return 0; }
  CopyFrame(ridden, rider);
  hog = HogPiece(&p, first, polys, poly_count);
  fold_to = LowestVertex(ridden, polys, poly_count);
  for (idx=0;idx<(int)ridden->length;idx++) {
    if (Root(&p, idx) == hog)
      rider->vertices[idx] = ridden->vertices[fold_to];
  }
  RideLift(seat_share, &rider->y, &rider->z);
  return 1;
}

static int AnyOfPiece(pieces *p, int piece, int vertex_count) {
  int idx;

  for (idx=0;idx<vertex_count && Root(p, idx) != piece;idx++);
  return idx;
}

/* everything but the hog folded into one of its points */
int RideHogFrame(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, svtx_frame *hog) {
  static pieces p;
  int idx, piece, fold_to;

  if (!Copyable(ridden, first, poly_count)) { return 0; }
  CopyFrame(ridden, hog);
  piece = HogPiece(&p, first, polys, poly_count);
  fold_to = AnyOfPiece(&p, piece, ridden->length);
  for (idx=0;idx<(int)ridden->length;idx++) {
    if (Root(&p, idx) != piece)
      hog->vertices[idx] = ridden->vertices[fold_to];
  }
  return 1;
}

typedef struct {
  int32_t low[3], high[3];
} extent;

static void Grow(extent *e, const svtx_frame *frame, uint16_t offset) {
  const svtx_vertex *v;
  int32_t at[3];
  int axis;

  v = &frame->vertices[VertexIdx(offset)];
  at[0] = frame->x - 128 + v->x;
  at[1] = frame->y - 128 + v->y;
  at[2] = frame->z - 128 + v->z;
  for (axis=0;axis<3;axis++) {
    e->low[axis] = at[axis] < e->low[axis] ? at[axis] : e->low[axis];
    e->high[axis] = at[axis] > e->high[axis] ? at[axis] : e->high[axis];
  }
}

static void Empty(extent *e) {
  int axis;

  for (axis=0;axis<3;axis++) {
    e->low[axis] = INT32_MAX;
    e->high[axis] = INT32_MIN;
  }
}

/* the vertices polygons use, the hog's and crash's apart */
static void Extents(pieces *p, int hog, const svtx_frame *frame, const tgeo_polygon *polys, uint32_t poly_count,
  extent *of_hog, extent *of_crash) {
  uint32_t i;
  extent *e;

  Empty(of_hog);
  Empty(of_crash);
  for (i=0;i<poly_count;i++) {
    e = Root(p, VertexIdx(polys[i].a_idx)) == hog ? of_hog : of_crash;
    Grow(e, frame, polys[i].a_idx);
    Grow(e, frame, polys[i].b_idx);
    Grow(e, frame, polys[i].c_idx);
  }
}

/* where crash's stand-in stands: on the ground where his feet are, rising to the hog's top as he gets on */
int RideSeat(const svtx_frame *ridden, const svtx_frame *first,
  const tgeo_polygon *polys, uint32_t poly_count, uint32_t seat_share, int32_t seat[3]) {
  static pieces p;
  extent of_hog, of_crash;
  int32_t feet;

  if (!Copyable(ridden, first, poly_count)) { return 0; }
  Extents(&p, HogPiece(&p, first, polys, poly_count), ridden, polys, poly_count, &of_hog, &of_crash);
  feet = of_crash.low[1];
  seat[0] = (of_crash.low[0] + of_crash.high[0]) / 2;
  seat[1] = feet + ((of_hog.high[1] - feet) * (int32_t)seat_share) / RIDE_SEATED;
  seat[2] = (of_crash.low[2] + of_crash.high[2]) / 2;
  return 1;
}

int RideRunFrame(int hog_frame_idx, int hog_frame_count, int run_frame_count) {
  return (hog_frame_idx * run_frame_count) / hog_frame_count;
}

uint32_t RideSeatShare(int stage, int frame_idx, int frame_count) {
  if (stage == RIDE_STANDING_BY) { return 0; }
  if (stage == RIDE_RIDING || frame_count < 2) { return RIDE_SEATED; }
  return (frame_idx * RIDE_SEATED) / (frame_count - 1);
}

static uint8_t Clamped(int32_t v, int32_t lo, int32_t hi) {
  if (v < lo) { return lo; }
  if (v > hi) { return hi; }
  return v;
}

static int32_t Turned(int32_t along, int32_t across, int32_t sin, int32_t cos) {
  return (along*cos + across*sin + 0x800) >> 12;
}

static uint8_t VertexByte(int32_t pos, int32_t frame_pos) {
  return Clamped(pos - (frame_pos - 128), 0, 255);
}

int RideTurn(const svtx_frame *from, uint32_t angle, svtx_frame *to) {
  const svtx_vertex *v;
  int32_t sin, cos, x, z;
  int idx;

  if (from->length > RIDE_MAX_VERTICES) { return 0; }
  CopyFrame(from, to);
  sin = msin(angle);
  cos = mcos(angle);
  for (idx=0;idx<(int)from->length;idx++) {
    v = &from->vertices[idx];
    x = from->x - 128 + v->x;
    z = from->z - 128 + v->z;
    to->vertices[idx].x = VertexByte(Turned(x, z, sin, cos), to->x);
    to->vertices[idx].z = VertexByte(Turned(z, -x, sin, cos), to->z);
    to->vertices[idx].normal_x = Turned(v->normal_x, v->normal_z, sin, cos);
    to->vertices[idx].normal_z = Turned(v->normal_z, -v->normal_x, sin, cos);
  }
  return 1;
}
