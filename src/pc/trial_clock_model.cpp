#include <cmath>
#include <cstring>
#include "trial_clock_model.h"

#define WORDS_A_COLOR (sizeof(tgeo_texinfo) / sizeof(uint32_t)) /* a polygon numbers its colour by words */
#define NORMAL_LENGTH 127

typedef struct {
  double x, y, z;
} point;

static const rgb8 colors[TRIAL_CLOCK_COLOR_COUNT] = {
  { 0xF0, 0xA8, 0x18 }, { 0xF8, 0xF8, 0xE8 }, { 0x20, 0x18, 0x30 }
};

static point CrossProduct(point a, point b) {
  return { a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x };
}

static point Difference(point a, point b) {
  return { b.x - a.x, b.y - a.y, b.z - a.z };
}

/* the way a triangle faces: its corners go anticlockwise, seen from its front */
static point Normal(point a, point b, point c) {
  point way;
  double length;

  way = CrossProduct(Difference(a, b), Difference(a, c));
  length = std::sqrt(way.x*way.x + way.y*way.y + way.z*way.z);
  return { way.x / length, way.y / length, way.z / length };
}

static uint16_t AddVertex(trial_clock_model *model, point at, point normal) {
  svtx_frame *frame;
  svtx_vertex *vertex;

  frame = TrialClockFrame(model);
  vertex = &frame->vertices[frame->length];
  vertex->x = (uint8_t)std::lround(TRIAL_CLOCK_MIDDLE + at.x);
  vertex->y = (uint8_t)std::lround(TRIAL_CLOCK_MIDDLE + at.y);
  vertex->z = (uint8_t)std::lround(TRIAL_CLOCK_MIDDLE + at.z);
  vertex->normal_x = (int8_t)std::lround(normal.x * NORMAL_LENGTH);
  vertex->normal_y = (int8_t)std::lround(normal.y * NORMAL_LENGTH);
  vertex->normal_z = (int8_t)std::lround(normal.z * NORMAL_LENGTH);
  return (uint16_t)(frame->length++ * sizeof(svtx_vertex));
}

static void AddTriangle(trial_clock_model *model, trial_clock_color color, point a, point b, point c) {
  tgeo_polygon *polygon;
  point normal;

  polygon = &model->polygons[TrialClockHeader(model)->poly_count++];
  normal = Normal(a, b, c);
  polygon->a_idx = AddVertex(model, a, normal);
  polygon->b_idx = AddVertex(model, c, normal); /* the game draws a side whose corners go clockwise */
  polygon->c_idx = AddVertex(model, b, normal);
  polygon->texinfo_idx = color * WORDS_A_COLOR;
}

static void AddQuad(trial_clock_model *model, trial_clock_color color, point a, point b, point c, point d) {
  AddTriangle(model, color, a, b, c);
  AddTriangle(model, color, a, c, d);
}

static point OnBack(point front) {
  return { -front.x, front.y, -front.z };
}

static void AddTriangleBothSides(trial_clock_model *model, trial_clock_color color, point a, point b, point c) {
  AddTriangle(model, color, a, b, c);
  AddTriangle(model, color, OnBack(a), OnBack(b), OnBack(c));
}

static void AddQuadBothSides(trial_clock_model *model, trial_clock_color color, point a, point b, point c, point d) {
  AddTriangleBothSides(model, color, a, b, c);
  AddTriangleBothSides(model, color, a, c, d);
}

static point OnRing(double radius, int step, double z) {
  double angle;

  angle = 2 * M_PI * step / TRIAL_CLOCK_SEGMENTS;
  return { radius * std::sin(angle), radius * std::cos(angle), z };
}

/* clockwise from the top */
static void AddCaseStep(trial_clock_model *model, int step) {
  const double depth = TRIAL_CLOCK_DEPTH, outer = TRIAL_CLOCK_RADIUS, inner = TRIAL_CLOCK_FACE_RADIUS;

  AddQuad(model, TRIAL_CLOCK_GOLD, OnRing(outer, step, depth), OnRing(outer, step + 1, depth),
    OnRing(outer, step + 1, -depth), OnRing(outer, step, -depth));
  AddQuadBothSides(model, TRIAL_CLOCK_GOLD, OnRing(inner, step + 1, depth), OnRing(outer, step + 1, depth),
    OnRing(outer, step, depth), OnRing(inner, step, depth));
}

/* a corner of the hands' outline, and the last step round the rim the face is joined to it from */
typedef struct {
  point at;
  int last_step;
} hands_corner;

/* at three o'clock: the outline of both hands, clockwise from the minute hand's tip */
static const point minute_tip_right = { 6, 54, TRIAL_CLOCK_DEPTH };
static const point hands_inside = { 6, 7, TRIAL_CLOCK_DEPTH };
static const point hour_tip_top = { 40, 7, TRIAL_CLOCK_DEPTH };
static const point hour_tip_bottom = { 40, -7, TRIAL_CLOCK_DEPTH };
static const point hour_start_bottom = { 6, -7, TRIAL_CLOCK_DEPTH };
static const point minute_start_left = { -6, -7, TRIAL_CLOCK_DEPTH };
static const point minute_tip_left = { -6, 54, TRIAL_CLOCK_DEPTH };

static const hands_corner hands_outline[] = {
  { minute_tip_right, 2 },
  { hands_inside, 2 },
  { hour_tip_top, 4 },
  { hour_tip_bottom, 6 },
  { hour_start_bottom, 8 },
  { minute_start_left, 12 },
  { minute_tip_left, TRIAL_CLOCK_SEGMENTS },
};

#define HANDS_CORNER_COUNT (int)(sizeof(hands_outline) / sizeof(hands_outline[0]))

/* the face's triangles from one corner of the hands to the rim, over some of its steps */
static void AddFaceFan(trial_clock_model *model, point corner, int from_step, int to_step) {
  const double radius = TRIAL_CLOCK_FACE_RADIUS, depth = TRIAL_CLOCK_DEPTH;
  int step;

  for (step=from_step;step<to_step;step++)
    AddTriangleBothSides(model, TRIAL_CLOCK_WHITE, corner, OnRing(radius, step + 1, depth),
      OnRing(radius, step, depth));
}

/* cut out round the hands: the game draws parts this close together over each other in any order */
static void AddFace(trial_clock_model *model) {
  point rim;
  int i, step;

  step = 0;
  for (i=0;i<HANDS_CORNER_COUNT;i++) {
    const hands_corner &corner = hands_outline[i], &next_corner = hands_outline[(i + 1) % HANDS_CORNER_COUNT];
    AddFaceFan(model, corner.at, step, corner.last_step);
    step = corner.last_step;
    rim = OnRing(TRIAL_CLOCK_FACE_RADIUS, step, TRIAL_CLOCK_DEPTH);
    AddTriangleBothSides(model, TRIAL_CLOCK_WHITE, corner.at, next_corner.at, rim);
  }
}

static void AddHands(trial_clock_model *model) {
  AddTriangleBothSides(model, TRIAL_CLOCK_DARK, minute_tip_left, minute_start_left, hour_start_bottom);
  AddTriangleBothSides(model, TRIAL_CLOCK_DARK, minute_tip_left, hour_start_bottom, hands_inside);
  AddTriangleBothSides(model, TRIAL_CLOCK_DARK, minute_tip_left, hands_inside, minute_tip_right);
  AddQuadBothSides(model, TRIAL_CLOCK_DARK, hour_start_bottom, hour_tip_bottom, hour_tip_top, hands_inside);
}

static void AddButton(trial_clock_model *model) {
  const double half_width = 14, bottom = TRIAL_CLOCK_RADIUS - 3, top = TRIAL_CLOCK_RADIUS + 22, z = 10;
  const trial_clock_color gold = TRIAL_CLOCK_GOLD;

  AddQuadBothSides(model, gold, { -half_width, bottom, z }, { half_width, bottom, z }, { half_width, top, z },
    { -half_width, top, z });
  AddQuad(model, gold, { half_width, bottom, z }, { half_width, bottom, -z }, { half_width, top, -z },
    { half_width, top, z });
  AddQuad(model, gold, { -half_width, bottom, -z }, { -half_width, bottom, z }, { -half_width, top, z },
    { -half_width, top, -z });
  AddQuad(model, gold, { -half_width, top, z }, { half_width, top, z }, { half_width, top, -z },
    { -half_width, top, -z });
}

static void SetUpHeader(tgeo_header *header) {
  int i;

  header->scale_x = header->scale_y = header->scale_z = TRIAL_CLOCK_SCALE;
  header->texinfo_count = TRIAL_CLOCK_COLOR_COUNT;
  for (i=0;i<TRIAL_CLOCK_COLOR_COUNT;i++)
    header->texinfos[i].rgb = colors[i];
}

void TrialClockMakeModel(trial_clock_model *model) {
  int step;

  memset(model, 0, sizeof(*model));
  SetUpHeader(TrialClockHeader(model));
  for (step=0;step<TRIAL_CLOCK_SEGMENTS;step++)
    AddCaseStep(model, step);
  AddFace(model);
  AddHands(model);
  AddButton(model);
}
