#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"
#include "standin_frame.h"

/* a triangle by its vertices, whichever corner it starts from */
static uint64_t TriangleKey(int a, int b, int c) {
  int t;

  if (a > b) { t = a; a = b; b = t; }
  if (b > c) { t = b; b = c; c = t; }
  if (a > b) { t = a; a = b; b = t; }
  return ((uint64_t)a << 42) | ((uint64_t)b << 21) | (uint64_t)c;
}

static int CompareKeys(const void *a, const void *b) {
  uint64_t x, y;

  x = *static_cast<const uint64_t*>(a);
  y = *static_cast<const uint64_t*>(b);
  return (x > y) - (x < y);
}

/* a mesh's triangles, sorted to be looked up quickly: a model has hundreds */
typedef struct {
  uint64_t *keys;
  int count;
} sorted_triangles;

static int SortTriangles(standin_mesh mesh, sorted_triangles *sorted) {
  int i;

  sorted->count = mesh.count;
  sorted->keys = static_cast<uint64_t*>(malloc(SDL_max(mesh.count, 1) * sizeof(uint64_t)));
  if (!sorted->keys) { return 0; }
  for (i=0;i<mesh.count;i++)
    sorted->keys[i] = TriangleKey(StandInCorner(&mesh.polys[i], 0), StandInCorner(&mesh.polys[i], 1),
      StandInCorner(&mesh.polys[i], 2));
  qsort(sorted->keys, mesh.count, sizeof(uint64_t), CompareKeys);
  return 1;
}

/* the mesh has poly's triangle, its vertices numbered shift lower */
static int HasTriangle(const sorted_triangles *mesh, const tgeo_polygon *poly, int shift) {
  uint64_t key;
  int k;

  for (k=0;k<3;k++) {
    if (StandInCorner(poly, k) - shift < 0) { return 0; }
  }
  key = TriangleKey(StandInCorner(poly, 0) - shift, StandInCorner(poly, 1) - shift, StandInCorner(poly, 2) - shift);
  return bsearch(&key, mesh->keys, mesh->count, sizeof(uint64_t), CompareKeys) != 0;
}

static int SharedTriangles(standin_mesh to, const sorted_triangles *from, int shift) {
  int i, shared;

  shared = 0;
  for (i=0;i<to.count;i++)
    shared += HasTriangle(from, &to.polys[i], shift);
  return shared;
}

int StandInMeshShift(standin_mesh to, standin_mesh from, int *shift) {
  sorted_triangles sorted;
  int k, shared, most;

  if (!to.count || !SortTriangles(from, &sorted)) { return 0; }
  most = 0;
  for (k=-STANDIN_SHIFT_MAX;k<=STANDIN_SHIFT_MAX;k++) {
    shared = SharedTriangles(to, &sorted, k);
    if (shared <= most) { continue; }
    most = shared;
    *shift = k;
  }
  free(sorted.keys);
  return most * 100 >= to.count * STANDIN_MESH_SHARED_PERCENT;
}

static int Partner(standin_mesh to, const sorted_triangles *from, int shift, const svtx_frame *frame,
  svtx_frame *retargeted, uint8_t *placed) {
  int i, k, v;

  for (i=0;i<to.count;i++) {
    if (!HasTriangle(from, &to.polys[i], shift)) { continue; }
    for (k=0;k<3;k++) {
      v = StandInCorner(&to.polys[i], k);
      if (v >= (int)retargeted->length || v - shift >= (int)frame->length) { return 0; }
      retargeted->vertices[v] = frame->vertices[v - shift];
      placed[v] = 1;
    }
  }
  return 1;
}

static int64_t DistanceSquared(const svtx_frame *frame, int a, int b) {
  int32_t at_a[3], at_b[3];
  int64_t sum;
  int axis;

  StandInAbsolute(frame, a, at_a);
  StandInAbsolute(frame, b, at_b);
  sum = 0;
  for (axis=0;axis<3;axis++)
    sum += (int64_t)(at_a[axis] - at_b[axis]) * (at_a[axis] - at_b[axis]);
  return SDL_max(sum, 1);
}

/* the partnered vertices nearest v in the pose, nearest first */
static int Nearest(const svtx_frame *pose, const uint8_t *partnered, int v, int nearest[STANDIN_RETARGET_NEAREST]) {
  int u, k, count;

  count = 0;
  for (u=0;u<(int)pose->length;u++) {
    if (!partnered[u]) { continue; }
    for (k=count;k>0 && DistanceSquared(pose, v, nearest[k-1]) > DistanceSquared(pose, v, u);k--) {
      if (k < STANDIN_RETARGET_NEAREST) { nearest[k] = nearest[k-1]; }
    }
    if (k < STANDIN_RETARGET_NEAREST) { nearest[k] = u; }
    count = SDL_min(count + 1, STANDIN_RETARGET_NEAREST);
  }
  return count;
}

/* v moved as its nearest partnered vertices are, nearer ones counting more (by 1 over their distance squared) */
static void PlaceByNearest(const svtx_frame *pose, svtx_frame *retargeted, int v, const uint8_t *partnered) {
  int nearest[STANDIN_RETARGET_NEAREST];
  int32_t at[3], posed[3];
  double moved[3], weight, weights;
  int k, axis, count;

  moved[0] = moved[1] = moved[2] = 0;
  count = Nearest(pose, partnered, v, nearest);
  weights = 0;
  for (k=0;k<count;k++) {
    weight = 1.0 / DistanceSquared(pose, v, nearest[k]);
    StandInAbsolute(retargeted, nearest[k], at);
    StandInAbsolute(pose, nearest[k], posed);
    for (axis=0;axis<3;axis++)
      moved[axis] += weight * (at[axis] - posed[axis]);
    weights += weight;
  }
  StandInAbsolute(pose, v, at);
  for (axis=0;axis<3;axis++)
    at[axis] += count ? (int32_t)SDL_floor(moved[axis] / weights + 0.5) : 0;
  StandInPlaceAt(retargeted, v, at, &pose->vertices[v]);
}

/*
 * frame, of the from model, as a frame of the to model, whose vertices are numbered shift higher: each vertex where
 * its partner is; one without (a patch of the to model's own) moved as its nearest partnered vertices in pose, a
 * frame of the to model's. not as its neighbours in the mesh: papu papu's back patch is joined to his crotch, and
 * stretched over his hip as his legs swung. 0 if the meshes don't fit their frames
 */
int StandInRetargetFrame(standin_mesh to, standin_mesh from, int shift, const svtx_frame *pose,
  const svtx_frame *frame, svtx_frame *retargeted) {
  static uint8_t placed[STANDIN_RETARGET_VERTICES_MAX];
  sorted_triangles sorted;
  int partnered, v;

  if (pose->length > STANDIN_RETARGET_VERTICES_MAX || !SortTriangles(from, &sorted)) { return 0; }
  memcpy(retargeted, frame, sizeof(svtx_frame));
  retargeted->length = pose->length;
  memset(placed, 0, pose->length);
  partnered = Partner(to, &sorted, shift, frame, retargeted, placed);
  free(sorted.keys);
  if (!partnered) { return 0; }
  for (v=0;v<(int)pose->length;v++) {
    if (!placed[v]) { PlaceByNearest(pose, retargeted, v, placed); }
  }
  return 1;
}

