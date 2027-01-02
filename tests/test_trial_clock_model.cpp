#include <algorithm>
#include <cmath>
#include <set>
#include "utest.h"
#include "pc/time_trial.h"
#include "pc/trial_clock_model.h"

static trial_clock_model *Model() {
  static trial_clock_model model;

  TrialClockMakeModel(&model);
  return &model;
}

static const svtx_vertex *Corner(trial_clock_model *model, int offset) {
  return &TrialClockFrame(model)->vertices[offset / sizeof(svtx_vertex)];
}

static int ColorOf(const tgeo_polygon *polygon) {
  return polygon->texinfo_idx / (sizeof(tgeo_texinfo) / sizeof(uint32_t));
}

#define FRONT  1
#define BACK  -1
#define SIDES  0

static int Faces(const svtx_vertex *corner) {
  return (corner->normal_z > 0) - (corner->normal_z < 0);
}

static double Area(const svtx_vertex *a, const svtx_vertex *b, const svtx_vertex *c) {
  const double ab[3] = { (double)b->x - a->x, (double)b->y - a->y, (double)b->z - a->z };
  const double ac[3] = { (double)c->x - a->x, (double)c->y - a->y, (double)c->z - a->z };

  return std::hypot(ab[1]*ac[2] - ab[2]*ac[1], ab[2]*ac[0] - ab[0]*ac[2], ab[0]*ac[1] - ab[1]*ac[0]) / 2;
}

/* of the parts of a colour that face a way, leaving out the button, which reaches over the case */
static double AreaFacing(int way, int color) {
  trial_clock_model *model = Model();
  double area = 0;

  for (uint32_t i=0;i<TrialClockHeader(model)->poly_count;i++) {
    const tgeo_polygon *polygon = &model->polygons[i];
    const svtx_vertex *a = Corner(model, polygon->a_idx);
    const svtx_vertex *b = Corner(model, polygon->b_idx);
    const svtx_vertex *c = Corner(model, polygon->c_idx);
    int is_button = std::max({ a->y, b->y, c->y }) > TRIAL_CLOCK_MIDDLE + TRIAL_CLOCK_RADIUS;
    if (ColorOf(polygon) == color && Faces(a) == way && !is_button) { area += Area(a, b, c); }
  }
  return area;
}

/* of a ring's flat segments, filled to its middle, with its corners on whole units as the model's are */
static double RingArea(double radius) {
  const double slice = 2*M_PI / TRIAL_CLOCK_SEGMENTS;
  double area = 0;

  for (int i=0;i<TRIAL_CLOCK_SEGMENTS;i++) {
    double x = std::round(radius * std::sin(i*slice)), y = std::round(radius * std::cos(i*slice));
    double next_x = std::round(radius * std::sin((i+1)*slice)), next_y = std::round(radius * std::cos((i+1)*slice));
    area += (next_x*y - x*next_y) / 2;
  }
  return area;
}

#define CLOSE_TO(area) ((area) / 100) /* corners are rounded to whole units */
#define HANDS_AREA (12*61 + 34*14)    /* the minute hand's, and the rest of the hour hand's */

UTEST(trial_clock_model, its_polygons_fit) {
  uint32_t count = TrialClockHeader(Model())->poly_count;

  ASSERT_GT(count, 0u);
  ASSERT_LE(count, (uint32_t)TRIAL_CLOCK_POLYGONS_MAX);
}

UTEST(trial_clock_model, its_vertices_fit) {
  uint32_t count = TrialClockFrame(Model())->length;

  ASSERT_GT(count, 0u);
  ASSERT_LE(count, (uint32_t)TRIAL_CLOCK_VERTICES_MAX);
}

UTEST(trial_clock_model, it_has_every_colour) {
  trial_clock_model *model = Model();
  std::set<int> used;

  for (uint32_t i=0;i<TrialClockHeader(model)->poly_count;i++)
    used.insert(ColorOf(&model->polygons[i]));
  ASSERT_EQ((size_t)TRIAL_CLOCK_COLOR_COUNT, used.size());
}

/* seen from the way its normals point, as the game draws only those */
UTEST(trial_clock_model, every_polygons_corners_go_clockwise_from_its_front) {
  trial_clock_model *model = Model();

  ASSERT_GT(TrialClockHeader(model)->poly_count, 0u);
  for (uint32_t i=0;i<TrialClockHeader(model)->poly_count;i++) {
    const svtx_vertex *a = Corner(model, model->polygons[i].a_idx);
    const svtx_vertex *b = Corner(model, model->polygons[i].b_idx);
    const svtx_vertex *c = Corner(model, model->polygons[i].c_idx);
    int ab[3] = { b->x - a->x, b->y - a->y, b->z - a->z };
    int ac[3] = { c->x - a->x, c->y - a->y, c->z - a->z };
    int along_normal = (ab[1]*ac[2] - ab[2]*ac[1]) * a->normal_x
      + (ab[2]*ac[0] - ab[0]*ac[2]) * a->normal_y
      + (ab[0]*ac[1] - ab[1]*ac[0]) * a->normal_z;
    ASSERT_LT(along_normal, 0);
  }
}

UTEST(trial_clock_model, it_has_both_hands_on_the_front) {
  ASSERT_NEAR(HANDS_AREA, AreaFacing(FRONT, TRIAL_CLOCK_DARK), CLOSE_TO(HANDS_AREA));
}

UTEST(trial_clock_model, it_has_both_hands_on_the_back) {
  ASSERT_NEAR(HANDS_AREA, AreaFacing(BACK, TRIAL_CLOCK_DARK), CLOSE_TO(HANDS_AREA));
}

/* the game draws parts this close together over each other in any order */
UTEST(trial_clock_model, the_face_and_hands_fill_the_rim_without_overlapping) {
  const double inside_rim = RingArea(TRIAL_CLOCK_FACE_RADIUS);

  ASSERT_NEAR(inside_rim, AreaFacing(FRONT, TRIAL_CLOCK_WHITE) + AreaFacing(FRONT, TRIAL_CLOCK_DARK),
    CLOSE_TO(inside_rim));
}

UTEST(trial_clock_model, its_rim_goes_all_the_way_round_the_front) {
  const double rim = RingArea(TRIAL_CLOCK_RADIUS) - RingArea(TRIAL_CLOCK_FACE_RADIUS);

  ASSERT_NEAR(rim, AreaFacing(FRONT, TRIAL_CLOCK_GOLD), CLOSE_TO(rim));
}

UTEST(trial_clock_model, its_case_goes_all_the_way_round_the_side) {
  const double round = 2*TRIAL_CLOCK_SEGMENTS * TRIAL_CLOCK_RADIUS * std::sin(M_PI / TRIAL_CLOCK_SEGMENTS);
  const double side = round * 2*TRIAL_CLOCK_DEPTH;

  ASSERT_NEAR(side, AreaFacing(SIDES, TRIAL_CLOCK_GOLD), CLOSE_TO(side));
}

UTEST(trial_clock_model, its_button_stands_up_over_the_case) {
  const int clear_of_the_case = 10;
  trial_clock_model *model = Model();
  int highest = 0;

  for (uint32_t i=0;i<TrialClockFrame(model)->length;i++)
    highest = std::max(highest, TrialClockFrame(model)->vertices[i].y - TRIAL_CLOCK_MIDDLE);
  ASSERT_GT(highest, TRIAL_CLOCK_RADIUS + clear_of_the_case);
}

UTEST(trial_clock_model, it_is_drawn_at_its_scale) {
  ASSERT_EQ((uint32_t)TRIAL_CLOCK_SCALE, (uint32_t)TrialClockHeader(Model())->scale_x);
  ASSERT_EQ((uint32_t)TRIAL_CLOCK_SCALE, (uint32_t)TrialClockHeader(Model())->scale_y);
  ASSERT_EQ((uint32_t)TRIAL_CLOCK_SCALE, (uint32_t)TrialClockHeader(Model())->scale_z);
}

static rgb8 DrawnColor(int color) {
  return TrialClockHeader(Model())->texinfos[color].rgb;
}

UTEST(trial_clock_model, its_header_counts_its_colours) {
  ASSERT_EQ((uint32_t)TRIAL_CLOCK_COLOR_COUNT, (uint32_t)TrialClockHeader(Model())->texinfo_count);
}

UTEST(trial_clock_model, its_case_is_gold) {
  rgb8 gold = DrawnColor(TRIAL_CLOCK_GOLD);

  ASSERT_GT(gold.r, gold.g);
  ASSERT_GT(gold.g, 2*gold.b);
}

UTEST(trial_clock_model, its_face_is_white) {
  rgb8 white = DrawnColor(TRIAL_CLOCK_WHITE);

  ASSERT_GT(std::min({ white.r, white.g, white.b }), 0xE0);
}

UTEST(trial_clock_model, its_hands_are_dark) {
  rgb8 dark = DrawnColor(TRIAL_CLOCK_DARK);

  ASSERT_LT(std::max({ dark.r, dark.g, dark.b }), 0x40);
}

UTEST(trial_clock_model, the_clock_is_touched_as_far_out_as_its_case) {
  const int one_unit = 4 << 8, scale_of_one = 0x1000;

  ASSERT_EQ(TRIAL_CLOCK_RADIUS * one_unit * TRIAL_CLOCK_SCALE / scale_of_one, TIME_TRIAL_CLOCK_REACH);
}
