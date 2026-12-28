#include "utest.h"
#include "pc/gfx/picturecull.h"

#define PROJ 320

static const picture_half half = { 256, 120 };

static vec at(int32_t x, int32_t y, int32_t z) {
  vec v;

  v.x = x; v.y = y; v.z = z;
  return v;
}

static int misses_triangle(vec a, vec b, vec c) {
  const vec seen[3] = { a, b, c };

  return PictureMissesPolygon(seen, 3, &half);
}

static int misses_sphere(vec middle, int32_t radius) {
  const picture_sphere sphere = { middle, radius };

  return PictureMissesSphere(&sphere, &half, PROJ);
}

UTEST(picturecull, a_triangle_in_the_picture_isnt_missed) {
  ASSERT_FALSE(misses_triangle(at(0, 0, 9), at(10, 0, 9), at(0, 10, 9)));
}

UTEST(picturecull, a_triangle_past_the_left_is_missed) {
  ASSERT_TRUE(misses_triangle(at(-257, 0, 9), at(-300, 0, 9), at(-300, 10, 9)));
}

UTEST(picturecull, a_triangle_past_the_right_is_missed) {
  ASSERT_TRUE(misses_triangle(at(257, 0, 9), at(300, 0, 9), at(300, 10, 9)));
}

UTEST(picturecull, a_triangle_above_is_missed) {
  ASSERT_TRUE(misses_triangle(at(0, -121, 9), at(9, -121, 9), at(0, -130, 9)));
}

UTEST(picturecull, a_triangle_below_is_missed) {
  ASSERT_TRUE(misses_triangle(at(0, 121, 9), at(9, 121, 9), at(0, 130, 9)));
}

UTEST(picturecull, a_triangle_touching_the_pictures_edge_isnt_missed) {
  ASSERT_FALSE(misses_triangle(at(256, 0, 9), at(300, 0, 9), at(300, 10, 9)));
}

UTEST(picturecull, a_triangle_reaching_across_the_whole_picture_isnt_missed) {
  ASSERT_FALSE(misses_triangle(at(-900, 0, 9), at(900, -900, 9), at(900, 900, 9)));
}

UTEST(picturecull, a_triangle_on_one_pixel_is_flat) {
  const vec corner = at(5, 5, 9);

  ASSERT_TRUE(PictureTriangleIsFlat(&corner, &corner, &corner));
}

UTEST(picturecull, a_triangle_covering_half_a_pixel_isnt_flat) {
  const vec a = at(5, 5, 9), b = at(6, 5, 9), c = at(5, 6, 9);

  ASSERT_FALSE(PictureTriangleIsFlat(&a, &b, &c));
}

UTEST(picturecull, a_sphere_ahead_isnt_missed) {
  ASSERT_FALSE(misses_sphere(at(0, 0, 5000), 100));
}

UTEST(picturecull, a_sphere_round_the_eye_isnt_missed) {
  ASSERT_FALSE(misses_sphere(at(500, 0, -500), 1000));
}

UTEST(picturecull, a_sphere_behind_is_missed) {
  ASSERT_TRUE(misses_sphere(at(0, 0, -5000), 4999));
}

UTEST(picturecull, a_sphere_far_to_the_side_is_missed) {
  ASSERT_TRUE(misses_sphere(at(-10000, 0, 5000), 1000));
}

UTEST(picturecull, a_sphere_far_above_is_missed) {
  ASSERT_TRUE(misses_sphere(at(0, -10000, 5000), 1000));
}

UTEST(picturecull, a_sphere_reaching_in_from_the_side_isnt_missed) {
  ASSERT_FALSE(misses_sphere(at(5000, 0, 5000), 1000));
}

static const picture_view view = { half, 100, 10000, PROJ, { 0, 0 } };

static int hides_triangle(vec a, vec b, vec c) {
  const vec corners[3] = { a, b, c };

  return PictureHidesTriangle(corners, &view);
}

UTEST(picturecull, a_triangle_in_view_isnt_hidden) {
  ASSERT_FALSE(hides_triangle(at(0, 0, 500), at(100, 0, 500), at(0, 100, 500)));
}

UTEST(picturecull, a_triangle_off_to_the_side_is_hidden) {
  ASSERT_TRUE(hides_triangle(at(900, 0, 500), at(990, 0, 500), at(900, 100, 500)));
}

UTEST(picturecull, a_triangle_crossing_the_near_plane_isnt_hidden) {
  ASSERT_FALSE(hides_triangle(at(900, 0, 500), at(990, 0, 500), at(900, 100, 99)));
}

UTEST(picturecull, a_triangle_too_far_to_cover_a_pixel_is_hidden) {
  ASSERT_TRUE(hides_triangle(at(0, 0, 9000), at(9, 0, 9000), at(0, 9, 9000)));
}

UTEST(picturecull, a_triangle_deeper_than_the_view_is_hidden) {
  ASSERT_TRUE(hides_triangle(at(0, 0, 10001), at(1000, 0, 10001), at(0, 1000, 10001)));
}

UTEST(picturecull, a_triangle_with_a_corner_in_the_views_depth_isnt_hidden) {
  ASSERT_FALSE(hides_triangle(at(0, 0, 10000), at(1000, 0, 10001), at(0, 1000, 10001)));
}
