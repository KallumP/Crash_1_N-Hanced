#include <string.h>
#include "ride.h"
#include "standin.h"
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

static int CanSplitRiderFromHog(
  const svtx_frame *ridden,
  const svtx_frame *first,
  uint32_t poly_count) {
  if (ridden->length > RIDE_MAX_VERTICES) { return 0; }
  return first->length == ridden->length && poly_count;
}

/* its piece: its feet are the model's lowest point in its animation's first frame (crash dips below them in a few
   later ones) */
static int FindHog(pieces *p, const svtx_frame *first, const tgeo_polygon *polys, uint32_t poly_count) {
  FindPieces(p, polys, poly_count, first->length);
  return Root(p, LowestVertex(first, polys, poly_count));
}

#define FOLD_HOG   1
#define FOLD_RIDER 0 /* crash and his shoes */

/*
 * the ridden frame with its hog, or its rider, folded to the vertex at
 * fold_to: polygons folded to one point draw nothing
 */
static void FoldAway(
  int fold_hog,
  int fold_to,
  const svtx_frame *ridden,
  const svtx_frame *first,
  const tgeo_polygon *polys,
  uint32_t poly_count,
  svtx_frame *folded) {
  static pieces p;
  int idx, hog, is_hogs;

  CopyFrame(ridden, folded);
  hog = FindHog(&p, first, polys, poly_count);
  for (idx=0;idx<(int)ridden->length;idx++) {
    is_hogs = Root(&p, idx) == hog;
    if (is_hogs == fold_hog)
      folded->vertices[idx] = ridden->vertices[fold_to];
  }
}

int RideRiderFrame(
  const svtx_frame *ridden,
  const svtx_frame *first,
  const tgeo_polygon *polys,
  uint32_t poly_count,
  svtx_frame *rider) {
  int lowest;

  if (!CanSplitRiderFromHog(ridden, first, poly_count)) { return 0; }
  lowest = LowestVertex(ridden, polys, poly_count);
  FoldAway(FOLD_HOG, lowest, ridden, first, polys, poly_count, rider);
  return 1;
}

void RideSeatRider(svtx_frame *rider, int32_t above_back, uint32_t seat_share) {
  rider->y += above_back * (int32_t)seat_share / RIDE_SEATED;
  rider->z += RIDE_SEAT_Z * (int32_t)seat_share / RIDE_SEATED;
}

int RideHogFrame(
  const svtx_frame *ridden,
  const svtx_frame *first,
  const tgeo_polygon *polys,
  uint32_t poly_count,
  svtx_frame *hog_alone) {
  int foot;

  if (!CanSplitRiderFromHog(ridden, first, poly_count)) { return 0; }
  foot = LowestVertex(first, polys, poly_count);
  FoldAway(FOLD_RIDER, foot, ridden, first, polys, poly_count, hog_alone);
  return 1;
}

/* how high the hog's back is in a frame, in its model's units: it rises and falls as it gallops */
int32_t RideHogBackY(
  const svtx_frame *ridden,
  const svtx_frame *first,
  const tgeo_polygon *polys,
  uint32_t poly_count) {
  static pieces p;
  const svtx_vertex *v;
  int32_t back;
  int idx, hog;

  if (!CanSplitRiderFromHog(ridden, first, poly_count)) { return 0; }
  hog = FindHog(&p, first, polys, poly_count);
  back = 0;
  for (idx=0;idx<(int)ridden->length;idx++) {
    v = &ridden->vertices[idx];
    if (Root(&p, idx) != hog || ridden->z - 128 + v->z >= RIDE_HOG_HEAD_Z) { continue; }
    if (ridden->y - 128 + v->y > back) { back = ridden->y - 128 + v->y; }
  }
  return back;
}

ride_fling RideFlung(
  const svtx_frame *ridden,
  const svtx_frame *first,
  const tgeo_polygon *polys,
  uint32_t poly_count) {
  static pieces p;
  ride_fling flung = { 0, 0 };
  int32_t y, z;
  int idx, hog, count;

  if (!CanSplitRiderFromHog(ridden, first, poly_count)) { return flung; }
  hog = FindHog(&p, first, polys, poly_count);
  for (idx=0, y=0, z=0, count=0;idx<(int)ridden->length;idx++) {
    if (Root(&p, idx) == hog) { continue; }
    y += ridden->vertices[idx].y;
    z += ridden->vertices[idx].z;
    count++;
  }
  if (!count) { return flung; }
  flung.up = ridden->y - 128 + y/count - RIDE_SEATED_MIDDLE_Y;
  flung.forward = ridden->z - 128 + z/count - RIDE_SEATED_MIDDLE_Z;
  return flung;
}

/* up from his seat in world units, a fall stretched to reach the floor from a mount of any height */
int32_t RideFallY(int32_t up, int32_t mount_top) {
  if (up >= 0) { return up; }
  return (int32_t)((int64_t)up * mount_top / RIDE_FLUNG_DOWN_Y);
}

int RideIsHogLevel(uint32_t lid) {
  return lid == LID_HOGWILD || lid == LID_WHOLEHOG;
}

int RideRunFrame(int hog_frame_idx, int hog_frame_count, int run_frame_count) {
  return (hog_frame_idx * run_frame_count) / hog_frame_count;
}

uint32_t RideSeatShare(int stage, int frame_idx, int frame_count) {
  if (stage == RIDE_STANDING_BY) { return 0; }
  if (stage == RIDE_RIDING || frame_count < 2) { return RIDE_SEATED; }
  return (frame_idx * RIDE_SEATED) / (frame_count - 1);
}

int32_t RideLiftY(int32_t mount_top, uint32_t seat_share) {
  return (int32_t)((int64_t)(mount_top - RIDE_HOG_BACK_Y) * seat_share / RIDE_SEATED);
}

/* a rider taller than crash has its head off the top of the screen */
int32_t RideRiderScale(int32_t scale, int32_t height) {
  if (height <= STANDIN_CRASH_HEIGHT_Y) { return scale; }
  return (int32_t)((int64_t)scale * STANDIN_CRASH_HEIGHT_Y / height);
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

/* turned about its middle, its vertices' normals left as they are: a coloured frame's hold its colours instead */
int RideTurnPlaces(const svtx_frame *from, uint32_t angle, svtx_frame *to) {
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
  }
  return 1;
}

int RideTurn(const svtx_frame *from, uint32_t angle, svtx_frame *to) {
  const svtx_vertex *v;
  int32_t sin, cos;
  int idx;

  if (!RideTurnPlaces(from, angle, to)) { return 0; }
  sin = msin(angle);
  cos = mcos(angle);
  for (idx=0;idx<(int)from->length;idx++) {
    v = &from->vertices[idx];
    to->vertices[idx].normal_x = Turned(v->normal_x, v->normal_z, sin, cos);
    to->vertices[idx].normal_z = Turned(v->normal_z, -v->normal_x, sin, cos);
  }
  return 1;
}
