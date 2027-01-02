#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"
#include "standin_frame.h"

#define WALK_FLOOR 8 /* a piece is on the floor if its lowest point is this near the model's */
#define WALK_KNEE  4 /* a leg's knee: its vertices this near its top; its toe, this near its bottom */
#define WALK_PI    3.14159265358979323846

typedef struct {
  int piece;           /* the root vertex of its piece, from the knee down */
  double knee[3];
  double toe[3];
  double hip[3];
  double stance;       /* the angle (about x) that brings its toe under the hips' middle */
  double splay;        /* the angle (about z) that brings its toe under its own side, a hip's width from the other */
} walk_leg;

typedef struct {
  walk_leg legs[2];
  int thighs;          /* the piece above the knees (the hips, and thighs down to the knee), or -1 */
  double blend;        /* how far above the hips the thighs blend into the body */
} walk_body;

static int PieceRoot(int *parent, int v) {
  while (parent[v] != v) {
    parent[v] = parent[parent[v]];
    v = parent[v];
  }
  return v;
}

/* a polygon's corners in one piece */
static void JoinCorners(int *parent, const tgeo_polygon *poly) {
  parent[PieceRoot(parent, StandInCorner(poly, 0))] = PieceRoot(parent, StandInCorner(poly, 1));
  parent[PieceRoot(parent, StandInCorner(poly, 1))] = PieceRoot(parent, StandInCorner(poly, 2));
}

/* each vertex's piece (the vertices joined to it by polygons), as a root vertex; -1 for one in no polygon */
static int Pieces(standin_mesh mesh, uint32_t count, int *piece) {
  int i, k, v;

  for (v=0;v<(int)count;v++)
    piece[v] = -1;
  for (i=0;i<mesh.count;i++) {
    for (k=0;k<3;k++) {
      v = StandInCorner(&mesh.polys[i], k);
      if (v >= (int)count) { return 0; }
      if (piece[v] < 0) { piece[v] = v; }
    }
    JoinCorners(piece, &mesh.polys[i]);
  }
  for (v=0;v<(int)count;v++) {
    if (piece[v] >= 0) { piece[v] = PieceRoot(piece, v); }
  }
  return 1;
}

static int32_t LowestOf(const svtx_frame *frame, const int *piece, int of) {
  int32_t at[3], lowest;
  int v;

  lowest = INT32_MAX;
  for (v=0;v<(int)frame->length;v++) {
    if (piece[v] < 0 || (of >= 0 && piece[v] != of)) { continue; }
    StandInAbsolute(frame, v, at);
    lowest = SDL_min(lowest, at[1]);
  }
  return lowest;
}

static int32_t HighestOf(const svtx_frame *frame, const int *piece, int of) {
  int32_t at[3], highest;
  int v;

  highest = INT32_MIN;
  for (v=0;v<(int)frame->length;v++) {
    if (piece[v] != of) { continue; }
    StandInAbsolute(frame, v, at);
    highest = SDL_max(highest, at[1]);
  }
  return highest;
}

/* the middle of a piece's vertices from height low to high */
static void MiddleOf(const svtx_frame *pose, const int *piece, int of, int32_t low, int32_t high, double middle[3]) {
  int32_t at[3];
  int v, axis, count;

  count = 0;
  middle[0] = middle[1] = middle[2] = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] != of) { continue; }
    StandInAbsolute(pose, v, at);
    if (at[1] < low || at[1] > high) { continue; }
    for (axis=0;axis<3;axis++)
      middle[axis] += at[axis];
    count++;
  }
  for (axis=0;axis<3;axis++)
    middle[axis] /= count;
}

/* the model's two legs, from the knee down: the pieces on the floor. 0 if it hasn't exactly two */
static int Legs(const svtx_frame *pose, const int *piece, walk_leg legs[2]) {
  int32_t floor, top, bottom;
  int v, k, count;

  floor = LowestOf(pose, piece, -1);
  count = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] != v || LowestOf(pose, piece, v) > floor + WALK_FLOOR) { continue; }
    if (count == 2) { return 0; }
    legs[count++].piece = v;
  }
  if (count < 2) { return 0; }
  for (k=0;k<2;k++) {
    top = HighestOf(pose, piece, legs[k].piece);
    bottom = LowestOf(pose, piece, legs[k].piece);
    MiddleOf(pose, piece, legs[k].piece, top - WALK_KNEE, top, legs[k].knee);
    MiddleOf(pose, piece, legs[k].piece, bottom, bottom + WALK_KNEE, legs[k].toe);
  }
  return 1;
}

/* the piece nearest the first knee that isn't a leg: the hips, with the thighs down to the knees */
static int Thighs(const svtx_frame *pose, const int *piece, const walk_leg legs[2]) {
  int32_t at[3];
  double d, nearest;
  int v, axis, thighs;

  thighs = -1;
  nearest = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] < 0 || piece[v] == legs[0].piece || piece[v] == legs[1].piece) { continue; }
    StandInAbsolute(pose, v, at);
    d = 0;
    for (axis=0;axis<3;axis++)
      d += (at[axis] - legs[0].knee[axis]) * (at[axis] - legs[0].knee[axis]);
    if (thighs < 0 || d < nearest) { nearest = d; thighs = piece[v]; }
  }
  return thighs;
}

static int NearestKnee(const walk_body *body, const int32_t at[3]) {
  double d[2];
  int k, axis;

  for (k=0;k<2;k++) {
    d[k] = 0;
    for (axis=0;axis<3;axis++)
      d[k] += (at[axis] - body->legs[k].knee[axis]) * (at[axis] - body->legs[k].knee[axis]);
  }
  return d[1] < d[0];
}

/*
 * which leg each thigh vertex swings with: below the hips, the thighs are apart, so each part joined below the hips
 * goes with the knee nearest its lowest vertex (not each vertex with its nearest knee: tawna's legs cross); above,
 * where they blend into the body, the nearer hip across. -1 for a vertex not in a thigh
 */
static void ThighSides(standin_mesh mesh, const svtx_frame *pose, const int *piece, const walk_body *body, int *side) {
  static int parent[STANDIN_RETARGET_VERTICES_MAX], lowest[STANDIN_RETARGET_VERTICES_MAX];
  int32_t at[3], low[3];
  int i, k, v, below;

  for (v=0;v<(int)pose->length;v++) {
    side[v] = -1;
    parent[v] = v;
    lowest[v] = v;
  }
  for (i=0;i<mesh.count;i++) {
    for (below=1, k=0;k<3;k++) {
      StandInAbsolute(pose, StandInCorner(&mesh.polys[i], k), at);
      below = below && piece[StandInCorner(&mesh.polys[i], k)] == body->thighs && at[1] < body->legs[0].hip[1];
    }
    if (!below) { continue; }
    JoinCorners(parent, &mesh.polys[i]);
  }
  for (v=0;v<(int)pose->length;v++) {
    if (body->thighs < 0 || piece[v] != body->thighs) { continue; }
    StandInAbsolute(pose, v, at);
    StandInAbsolute(pose, lowest[PieceRoot(parent, v)], low);
    if (at[1] < low[1]) { lowest[PieceRoot(parent, v)] = v; }
  }
  for (v=0;v<(int)pose->length;v++) {
    if (body->thighs < 0 || piece[v] != body->thighs) { continue; }
    StandInAbsolute(pose, v, at);
    if (at[1] < body->legs[0].hip[1]) {
      StandInAbsolute(pose, lowest[PieceRoot(parent, v)], low);
      side[v] = NearestKnee(body, low);
    } else {
      side[v] = SDL_fabs(at[0] - body->legs[1].hip[0]) < SDL_fabs(at[0] - body->legs[0].hip[0]);
    }
  }
}

static int NearestOfPiece(const svtx_frame *pose, const int *piece, int of, const double to[3]) {
  int32_t at[3];
  double d, nearest;
  int v, axis, found;

  found = -1;
  nearest = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (piece[v] != of) { continue; }
    StandInAbsolute(pose, v, at);
    d = 0;
    for (axis=0;axis<3;axis++)
      d += (at[axis] - to[axis]) * (at[axis] - to[axis]);
    if (found < 0 || d < nearest) { nearest = d; found = v; }
  }
  return found;
}

/* whether a and b are joined by polygons of their piece lying no higher than height */
static int JoinedBelow(standin_mesh mesh, const svtx_frame *pose, const int *piece, int a, int b, int32_t height) {
  static int parent[STANDIN_RETARGET_VERTICES_MAX];
  int32_t at[3];
  int i, k, v, below;

  for (v=0;v<(int)pose->length;v++)
    parent[v] = v;
  for (i=0;i<mesh.count;i++) {
    for (below=1, k=0;k<3;k++) {
      StandInAbsolute(pose, StandInCorner(&mesh.polys[i], k), at);
      below = below && piece[StandInCorner(&mesh.polys[i], k)] == piece[a] && at[1] <= height;
    }
    if (!below) { continue; }
    JoinCorners(parent, &mesh.polys[i]);
  }
  return PieceRoot(parent, a) == PieceRoot(parent, b);
}

/*
 * the height where the thighs join, from below: crash, carrying tawna in the ending, has feet of their own and both
 * legs in one piece, so a shin's length above his feet is at his shins. 0 if they don't join
 */
static int32_t ThighsJoin(standin_mesh mesh, const svtx_frame *pose, const int *piece, const walk_body *body) {
  int32_t low, high, mid;
  int a, b;

  if (body->thighs < 0) { return 0; }
  a = NearestOfPiece(pose, piece, body->thighs, body->legs[0].knee);
  b = NearestOfPiece(pose, piece, body->thighs, body->legs[1].knee);
  low = LowestOf(pose, piece, body->thighs);
  high = HighestOf(pose, piece, body->thighs);
  if (a == b || !JoinedBelow(mesh, pose, piece, a, b, high)) { return 0; }
  while (low < high) {
    mid = low + (high - low) / 2;
    if (JoinedBelow(mesh, pose, piece, a, b, mid)) { high = mid; } else { low = mid + 1; }
  }
  return high;
}

/* each hip: the middle of the top of its thigh, at the hips' height; over its knee, for a leg without a thigh */
static void Hips(const svtx_frame *pose, const int *piece, const int *side, walk_body *body, double hip_y) {
  double sum[2][2];
  int32_t at[3];
  int count[2], v, k;

  memset(sum, 0, sizeof(sum));
  count[0] = count[1] = 0;
  for (v=0;v<(int)pose->length;v++) {
    if (side[v] < 0) { continue; }
    StandInAbsolute(pose, v, at);
    if (at[1] >= hip_y || at[1] < hip_y - body->blend) { continue; }
    sum[side[v]][0] += at[0];
    sum[side[v]][1] += at[2];
    count[side[v]]++;
  }
  for (k=0;k<2;k++) {
    body->legs[k].hip[0] = count[k] ? sum[k][0] / count[k] : body->legs[k].knee[0];
    body->legs[k].hip[1] = hip_y;
    body->legs[k].hip[2] = count[k] ? sum[k][1] / count[k] : body->legs[k].knee[2];
  }
}

/*
 * each leg tipped across (about z, at its hip) to put its toe under its own side: the hips' middle, a hip's width
 * apart (at least half a thigh's length: tawna's hips are at one place across, one ahead of the other), the leg whose
 * toe is further along x on that side
 */
static void Splay(walk_body *body) {
  double middle, half, target, dx, dy, r;
  int k, plus;

  middle = (body->legs[0].hip[0] + body->legs[1].hip[0]) / 2;
  half = SDL_max(SDL_fabs(body->legs[0].hip[0] - body->legs[1].hip[0]),
    (body->legs[0].hip[1] - (body->legs[0].knee[1] + body->legs[1].knee[1]) / 2) / 2) / 2;
  plus = body->legs[1].toe[0] > body->legs[0].toe[0];
  for (k=0;k<2;k++) {
    target = (k == plus ? half : -half) + middle - body->legs[k].hip[0];
    dx = body->legs[k].toe[0] - body->legs[k].hip[0];
    dy = body->legs[k].hip[1] - body->legs[k].toe[1];
    r = SDL_sqrt(dx*dx + dy*dy);
    body->legs[k].splay = SDL_asin(SDL_clamp(target / r, -1, 1)) - SDL_atan2(dx, dy);
  }
}

/*
 * how its legs swing, facing the way crash does (along z): each from a hip a shin's length above its knees (the same
 * height for both, as tawna stands with one knee bent), first brought under its own side, and under the hips' middle
 * front to back (tawna's thighs are one ahead of the other: under its own hip, one foot stayed ahead, and half her
 * stride crossed). 0 for a model without two legs of their own
 */
static int Body(standin_mesh mesh, const svtx_frame *pose, int *piece, int *side, walk_body *body) {
  double hip_y, middle, dz, dy, r;
  int k;

  if (!Pieces(mesh, pose->length, piece) || !Legs(pose, piece, body->legs)) { return 0; }
  hip_y = 0;
  for (k=0;k<2;k++)
    hip_y += (2*body->legs[k].knee[1] - body->legs[k].toe[1]) / 2;
  body->thighs = Thighs(pose, piece, body->legs);
  hip_y = SDL_max(hip_y, ThighsJoin(mesh, pose, piece, body));
  body->blend = SDL_max((hip_y - (body->legs[0].knee[1] + body->legs[1].knee[1]) / 2) / 3, 1);
  for (k=0;k<2;k++) {
    body->legs[k].hip[0] = body->legs[k].knee[0];
    body->legs[k].hip[1] = hip_y;
    body->legs[k].hip[2] = body->legs[k].knee[2];
  }
  ThighSides(mesh, pose, piece, body, side);
  Hips(pose, piece, side, body, hip_y);
  Splay(body);
  middle = (body->legs[0].hip[2] + body->legs[1].hip[2]) / 2;
  for (k=0;k<2;k++) {
    dz = body->legs[k].toe[2] - body->legs[k].hip[2];
    dy = hip_y - body->legs[k].toe[1];
    r = SDL_sqrt(dz*dz + dy*dy);
    body->legs[k].stance = SDL_asin(SDL_clamp((middle - body->legs[k].hip[2]) / r, -1, 1)) - SDL_atan2(dz, dy);
  }
  return 1;
}

/* p turned by angle about the line through centre along axis (unit length) */
static void Turned(const double p[3], const double centre[3], const double axis[3], double angle, double out[3]) {
  double d[3], cross[3], dot, c, s;
  int i;

  for (i=0;i<3;i++)
    d[i] = p[i] - centre[i];
  cross[0] = axis[1]*d[2] - axis[2]*d[1];
  cross[1] = axis[2]*d[0] - axis[0]*d[2];
  cross[2] = axis[0]*d[1] - axis[1]*d[0];
  dot = axis[0]*d[0] + axis[1]*d[1] + axis[2]*d[2];
  c = SDL_cos(angle);
  s = SDL_sin(angle);
  for (i=0;i<3;i++)
    out[i] = centre[i] + d[i]*c + cross[i]*s + axis[i]*dot*(1 - c);
}

static int8_t NormalPart(double part) {
  return (int8_t)SDL_clamp((int)SDL_floor(part + 0.5), -127, 127);
}

/* v of pose, bent by bend about the knee (0 for a thigh), splayed by splay and swung by swing about the hip */
static void Swing(const svtx_frame *pose, int v, const walk_leg *leg, const double across[3], double bend,
  double splay, double swing, svtx_frame *walked) {
  static const double origin[3] = { 0, 0, 0 }, forward[3] = { 0, 0, 1 };
  const svtx_vertex *from;
  double p[3], bent[3], splayed[3], out[3];
  int32_t at[3];
  int i;

  StandInAbsolute(pose, v, at);
  for (i=0;i<3;i++)
    p[i] = at[i];
  Turned(p, leg->knee, across, bend, bent);
  Turned(bent, leg->hip, forward, splay, splayed);
  Turned(splayed, leg->hip, across, swing, out);
  for (i=0;i<3;i++)
    at[i] = (int32_t)SDL_floor(out[i] + 0.5);
  from = &pose->vertices[v];
  StandInPlaceAt(walked, v, at, from);
  p[0] = from->normal_x; p[1] = from->normal_y; p[2] = from->normal_z;
  Turned(p, origin, across, bend, bent);
  Turned(bent, origin, forward, splay, splayed);
  Turned(splayed, origin, across, swing, out);
  walked->vertices[v].normal_x = NormalPart(out[0]);
  walked->vertices[v].normal_y = NormalPart(out[1]);
  walked->vertices[v].normal_z = NormalPart(out[2]);
}

/* the thighs, each with its leg: whole below the hips (tawna's shorts' legs with them), and less above, into the
   body */
static void SwingThighs(const svtx_frame *pose, const int *side, const walk_body *body, const double swing[2],
  svtx_frame *walked) {
  static const double across[3] = { -1, 0, 0 };
  double hip_y, weight;
  int32_t at[3];
  int v;

  hip_y = body->legs[0].hip[1];
  for (v=0;v<(int)pose->length;v++) {
    if (side[v] < 0) { continue; }
    StandInAbsolute(pose, v, at);
    if (at[1] >= hip_y + body->blend) { continue; }
    weight = SDL_min((hip_y + body->blend - at[1]) / body->blend, 1);
    Swing(pose, v, &body->legs[side[v]], across, 0, weight * body->legs[side[v]].splay, weight * swing[side[v]],
      walked);
  }
}

/*
 * a step of a walk built from pose, of a model facing the way crash does: each leg (a piece on the floor, from the
 * knee down, and the thigh above it in the hips' piece), brought under its hip, swings from it, forward and back
 * opposite the other; a leg coming forward bends at the knee. the frame kept on the floor by its lowest point, so it
 * bobs as the legs spread. 0 for a model without two legs of their own
 */
int StandInWalkFrame(standin_mesh mesh, const svtx_frame *pose, int step, svtx_frame *walked) {
  static const double across[3] = { -1, 0, 0 };
  static int piece[STANDIN_RETARGET_VERTICES_MAX], side[STANDIN_RETARGET_VERTICES_MAX];
  walk_body body;
  double phase, swing[2], bend[2];
  int v, k;

  if (pose->length > STANDIN_RETARGET_VERTICES_MAX || !Body(mesh, pose, piece, side, &body)) { return 0; }
  memcpy(walked, pose, sizeof(svtx_frame) + pose->length*sizeof(svtx_vertex));
  for (k=0;k<2;k++) {
    phase = 2 * WALK_PI * step / STANDIN_WALK_STEPS + k * WALK_PI;
    swing[k] = body.legs[k].stance + STANDIN_WALK_SWING * WALK_PI / 180 * SDL_sin(phase);
    bend[k] = -STANDIN_WALK_BEND * WALK_PI / 180 * SDL_max(SDL_cos(phase), 0);
  }
  for (v=0;v<(int)pose->length;v++) {
    for (k=0;k<2;k++) {
      if (piece[v] == body.legs[k].piece) {
        Swing(pose, v, &body.legs[k], across, bend[k], body.legs[k].splay, swing[k], walked);
      }
    }
  }
  SwingThighs(pose, side, &body, swing, walked);
  walked->y += LowestOf(pose, piece, -1) - LowestOf(walked, piece, -1);
  return 1;
}

/* walks built at load, by the made-up names the move table gives them, and the poses they're built from */
static const char *built_walks[][2] = {
  { "TaWkV", "Ta1BV:12-12" }, /* tawna: her two animations pose, neither walks */
  { "TcWkV", "Ta1VV:0-0" }, /* crash, carrying tawna: his animations bounce her about */
};

/* the pose a built walk is built from; 0 for an animation from the game's files */
const char *StandInBuiltWalkPose(const char *anim) {
  size_t i;

  for (i=0;i<sizeof(built_walks)/sizeof(built_walks[0]);i++) {
    if (!strcmp(built_walks[i][0], anim)) { return built_walks[i][1]; }
  }
  return 0;
}
