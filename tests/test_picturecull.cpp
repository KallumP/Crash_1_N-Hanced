#include "utest.h"
#include "pc/gfx/picturecull.h"

#define PROJ 320

static const picture_half half = { 256, 120 };

static vec at(int32_t x, int32_t y, int32_t z) {
  vec v;

  v.x = x; v.y = y; v.z = z;
  return v;
}

static vec on_screen(int32_t x, int32_t y) {
  return at(x, y, 1);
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
  ASSERT_FALSE(misses_triangle(on_screen(0, 0), on_screen(10, 0), on_screen(0, 10)));
}

UTEST(picturecull, a_triangle_past_the_left_is_missed) {
  ASSERT_TRUE(misses_triangle(on_screen(-257, 0), on_screen(-300, 0), on_screen(-300, 10)));
}

UTEST(picturecull, a_triangle_past_the_right_is_missed) {
  ASSERT_TRUE(misses_triangle(on_screen(257, 0), on_screen(300, 0), on_screen(300, 10)));
}

UTEST(picturecull, a_triangle_above_is_missed) {
  ASSERT_TRUE(misses_triangle(on_screen(0, -121), on_screen(9, -121), on_screen(0, -130)));
}

UTEST(picturecull, a_triangle_below_is_missed) {
  ASSERT_TRUE(misses_triangle(on_screen(0, 121), on_screen(9, 121), on_screen(0, 130)));
}

UTEST(picturecull, a_triangle_touching_the_left_edge_isnt_missed) {
  ASSERT_FALSE(misses_triangle(on_screen(-256, 0), on_screen(-300, 0), on_screen(-300, 10)));
}

UTEST(picturecull, a_triangle_touching_the_right_edge_isnt_missed) {
  ASSERT_FALSE(misses_triangle(on_screen(256, 0), on_screen(300, 0), on_screen(300, 10)));
}

UTEST(picturecull, a_triangle_touching_the_top_edge_isnt_missed) {
  ASSERT_FALSE(misses_triangle(on_screen(0, -120), on_screen(9, -121), on_screen(0, -130)));
}

UTEST(picturecull, a_triangle_touching_the_bottom_edge_isnt_missed) {
  ASSERT_FALSE(misses_triangle(on_screen(0, 120), on_screen(9, 121), on_screen(0, 130)));
}

UTEST(picturecull, a_triangle_reaching_across_the_whole_picture_isnt_missed) {
  ASSERT_FALSE(misses_triangle(on_screen(-900, 0), on_screen(900, -900), on_screen(900, 900)));
}

UTEST(picturecull, a_triangle_from_above_to_below_the_picture_isnt_missed) {
  ASSERT_FALSE(misses_triangle(on_screen(0, -900), on_screen(9, -900), on_screen(0, 900)));
}

static int covers_nothing(vec a, vec b, vec c) {
  return PictureTriangleCoversNothing(&a, &b, &c);
}

UTEST(picturecull, a_triangle_on_one_pixel_covers_nothing) {
  ASSERT_TRUE(covers_nothing(on_screen(5, 5), on_screen(5, 5), on_screen(5, 5)));
}

UTEST(picturecull, a_triangle_with_its_corners_in_a_line_covers_nothing) {
  ASSERT_TRUE(covers_nothing(on_screen(0, 0), on_screen(2, 1), on_screen(4, 2)));
}

UTEST(picturecull, a_triangle_half_a_pixel_big_covers_something) {
  ASSERT_FALSE(covers_nothing(on_screen(5, 5), on_screen(6, 5), on_screen(5, 6)));
}

UTEST(picturecull, a_triangle_with_its_corners_clockwise_covers_something) {
  ASSERT_FALSE(covers_nothing(on_screen(0, 0), on_screen(7, 2), on_screen(3, 8)));
}

UTEST(picturecull, a_triangle_with_its_corners_anticlockwise_covers_something) {
  ASSERT_FALSE(covers_nothing(on_screen(0, 0), on_screen(3, 8), on_screen(7, 2)));
}

UTEST(picturecull, a_triangle_whose_area_is_past_32_bits_covers_something) {
  ASSERT_FALSE(covers_nothing(on_screen(0, 0), on_screen(65536, 0), on_screen(0, 65536)));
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

UTEST(picturecull, a_sphere_behind_reaching_level_with_the_eye_isnt_missed) {
  ASSERT_FALSE(misses_sphere(at(0, 0, -5000), 5000));
}

/* its middle is 780.9 from what the picture's sides take in */
#define BESIDE at(-5000, 0, 5000)

UTEST(picturecull, a_sphere_just_short_of_the_side_is_missed) {
  ASSERT_TRUE(misses_sphere(BESIDE, 780));
}

UTEST(picturecull, a_sphere_just_reaching_in_from_the_side_isnt_missed) {
  ASSERT_FALSE(misses_sphere(BESIDE, 781));
}

/* its middle is 1053.4 from what the picture's top takes in */
#define ABOVE at(0, -3000, 5000)

UTEST(picturecull, a_sphere_just_short_of_the_top_is_missed) {
  ASSERT_TRUE(misses_sphere(ABOVE, 1053));
}

UTEST(picturecull, a_sphere_just_reaching_in_from_the_top_isnt_missed) {
  ASSERT_FALSE(misses_sphere(ABOVE, 1054));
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
