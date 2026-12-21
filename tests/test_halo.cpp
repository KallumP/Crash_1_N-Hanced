#include <stdlib.h>
#include "utest.h"
#include "pc/gfx/halo.h"

#define RADIUS 100

static const vec MIDDLE = { 40, -20, 300 };
static const rgb8 ORANGE = { 255, 160, 40 };

static void Halo(halo_triangle *triangles) {
  HaloTriangles(&MIDDLE, RADIUS, ORANGE, triangles);
}

static int32_t SquaredDistanceFromMiddle(const vec *corner) {
  int32_t dx, dy;

  dx = corner->x - MIDDLE.x;
  dy = corner->y - MIDDLE.y;
  return dx*dx + dy*dy;
}

UTEST(halo, every_triangle_starts_at_the_middle) {
  halo_triangle triangles[HALO_TRIANGLES];
  int i;

  Halo(triangles);
  for (i=0;i<HALO_TRIANGLES;i++) {
    ASSERT_EQ(MIDDLE.x, triangles[i].verts[0].x);
    ASSERT_EQ(MIDDLE.y, triangles[i].verts[0].y);
  }
}

UTEST(halo, the_middle_is_the_halos_colour) {
  halo_triangle triangles[HALO_TRIANGLES];
  int i;

  Halo(triangles);
  for (i=0;i<HALO_TRIANGLES;i++) {
    ASSERT_EQ(ORANGE.r, triangles[i].colors[0].r);
    ASSERT_EQ(ORANGE.g, triangles[i].colors[0].g);
    ASSERT_EQ(ORANGE.b, triangles[i].colors[0].b);
  }
}

static int OffTheRim(const vec *corner) {
  return abs(SquaredDistanceFromMiddle(corner) - RADIUS*RADIUS);
}

UTEST(halo, the_rim_is_the_radius_from_the_middle) {
  halo_triangle triangles[HALO_TRIANGLES];
  int i;

  Halo(triangles);
  for (i=0;i<HALO_TRIANGLES;i++) {
    ASSERT_LE(OffTheRim(&triangles[i].verts[1]), 2*RADIUS);
    ASSERT_LE(OffTheRim(&triangles[i].verts[2]), 2*RADIUS);
  }
}

static int Brightness(rgb8 color) {
  return color.r + color.g + color.b;
}

UTEST(halo, the_rim_is_black_so_it_adds_nothing) {
  halo_triangle triangles[HALO_TRIANGLES];
  int i;

  Halo(triangles);
  for (i=0;i<HALO_TRIANGLES;i++) {
    ASSERT_EQ(0, Brightness(triangles[i].colors[1]));
    ASSERT_EQ(0, Brightness(triangles[i].colors[2]));
  }
}

UTEST(halo, each_triangle_starts_on_the_rim_where_the_one_before_ended) {
  halo_triangle triangles[HALO_TRIANGLES];
  int i, before;

  Halo(triangles);
  for (i=0;i<HALO_TRIANGLES;i++) {
    before = (i + HALO_TRIANGLES - 1) % HALO_TRIANGLES;
    ASSERT_EQ(triangles[before].verts[2].x, triangles[i].verts[1].x);
    ASSERT_EQ(triangles[before].verts[2].y, triangles[i].verts[1].y);
  }
}

UTEST(halo, every_corner_is_at_the_middles_depth) {
  halo_triangle triangles[HALO_TRIANGLES];
  int i;

  Halo(triangles);
  for (i=0;i<HALO_TRIANGLES;i++) {
    ASSERT_EQ(MIDDLE.z, triangles[i].verts[1].z);
    ASSERT_EQ(MIDDLE.z, triangles[i].verts[2].z);
  }
}

UTEST(halo, a_colour_scaled_to_its_whole_is_unchanged) {
  ASSERT_EQ(ORANGE.g, HaloScaledColor(ORANGE, 100).g);
}

UTEST(halo, a_colour_scaled_to_half_is_half_as_bright) {
  ASSERT_EQ(ORANGE.g / 2, HaloScaledColor(ORANGE, 50).g);
}

UTEST(halo, a_colour_scaled_to_nothing_is_black) {
  rgb8 none = HaloScaledColor(ORANGE, 0);
  ASSERT_EQ(0, none.r | none.g | none.b);
}

UTEST(halo, a_pulse_starts_at_its_dimmest) {
  ASSERT_EQ(ORANGE.r * HALO_DIMMEST_PERCENT / 100, HaloPulsedColor(ORANGE, 0).r);
}

UTEST(halo, half_way_through_a_pulse_its_colour_is_full) {
  ASSERT_EQ(ORANGE.r, HaloPulsedColor(ORANGE, HALO_PULSE_FRAMES / 2).r);
}

UTEST(halo, a_pulse_brightens_on_its_way_to_full) {
  rgb8 quarter_way;

  quarter_way = HaloPulsedColor(ORANGE, HALO_PULSE_FRAMES / 4);
  ASSERT_GT(quarter_way.g, HaloPulsedColor(ORANGE, 0).g);
  ASSERT_LT(quarter_way.g, ORANGE.g);
}

UTEST(halo, a_pulse_dims_again_after_full) {
  rgb8 three_quarters;

  three_quarters = HaloPulsedColor(ORANGE, HALO_PULSE_FRAMES * 3 / 4);
  ASSERT_EQ(HaloPulsedColor(ORANGE, HALO_PULSE_FRAMES / 4).g, three_quarters.g);
}

UTEST(halo, the_pulse_comes_round_again) {
  rgb8 now, a_pulse_on;

  now = HaloPulsedColor(ORANGE, 7);
  a_pulse_on = HaloPulsedColor(ORANGE, 7 + HALO_PULSE_FRAMES);
  ASSERT_EQ(now.b, a_pulse_on.b);
}
