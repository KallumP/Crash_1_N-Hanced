#include <algorithm>
#include <cmath>
#include <set>
#include "utest.h"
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

/* the area on the front of the polygons of a colour; the corners' order makes it negative */
static double FrontArea(trial_clock_model *model, int color) {
  double area = 0;

  for (uint32_t i=0;i<TrialClockHeader(model)->poly_count;i++) {
    const tgeo_polygon *polygon = &model->polygons[i];
    const svtx_vertex *a = Corner(model, polygon->a_idx);
    const svtx_vertex *b = Corner(model, polygon->b_idx);
    const svtx_vertex *c = Corner(model, polygon->c_idx);
    if (ColorOf(polygon) != color || a->normal_z <= 0) { continue; }
    area -= ((b->x - a->x)*(c->y - a->y) - (b->y - a->y)*(c->x - a->x)) / 2.0;
  }
  return area;
}

static int HandsOnSide(trial_clock_model *model, int side) {
  for (uint32_t i=0;i<TrialClockHeader(model)->poly_count;i++) {
    const tgeo_polygon *polygon = &model->polygons[i];
    if (ColorOf(polygon) == TRIAL_CLOCK_DARK && Corner(model, polygon->a_idx)->normal_z * side > 0) { return 1; }
  }
  return 0;
}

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

UTEST(trial_clock_model, it_has_hands_on_the_front) {
  ASSERT_TRUE(HandsOnSide(Model(), 1));
}

UTEST(trial_clock_model, it_has_hands_on_the_back) {
  ASSERT_TRUE(HandsOnSide(Model(), -1));
}

/* the game draws models this close together over each other in any order */
UTEST(trial_clock_model, the_face_and_hands_fill_the_rim_without_overlapping) {
  const double slice = 2 * M_PI / TRIAL_CLOCK_SEGMENTS;
  const double inside_rim = TRIAL_CLOCK_SEGMENTS * TRIAL_CLOCK_FACE_RADIUS * TRIAL_CLOCK_FACE_RADIUS
    * std::sin(slice) / 2;
  trial_clock_model *model = Model();

  ASSERT_NEAR(inside_rim, FrontArea(model, TRIAL_CLOCK_WHITE) + FrontArea(model, TRIAL_CLOCK_DARK),
    inside_rim / 100);
}

UTEST(trial_clock_model, its_button_is_on_top) {
  trial_clock_model *model = Model();
  int highest = 0;

  for (uint32_t i=0;i<TrialClockFrame(model)->length;i++)
    highest = std::max(highest, TrialClockFrame(model)->vertices[i].y - TRIAL_CLOCK_MIDDLE);
  ASSERT_GT(highest, TRIAL_CLOCK_RADIUS);
}
