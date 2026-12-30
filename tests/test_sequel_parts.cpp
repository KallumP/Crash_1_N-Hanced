#include <string.h>
#include "utest.h"
#include "pc/sequel_parts.h"
#include "pc/standin.h"

static const uint8_t pink[3] = { 200, 100, 0 };

static sequel_triangle Triangle(int a, int b, int c) {
  sequel_triangle tri;

  memset(&tri, 0, sizeof(tri));
  tri.vertices[0] = a; tri.vertices[1] = b; tri.vertices[2] = c;
  return tri;
}

UTEST(sequel_parts, a_part_is_the_triangles_joined_to_its_vertex) {
  sequel_triangle tris[] = { Triangle(0, 1, 2), Triangle(5, 6, 7), Triangle(7, 8, 9) };

  ASSERT_EQ(2, SequelKeepPart(tris, 3, 9));
  ASSERT_EQ(5, tris[0].vertices[0]);
  ASSERT_EQ(7, tris[1].vertices[0]);
}

UTEST(sequel_parts, a_triangle_joined_by_a_later_one_is_of_the_part) {
  sequel_triangle tris[] = { Triangle(0, 1, 2), Triangle(5, 6, 7), Triangle(2, 3, 5) };

  ASSERT_EQ(3, SequelKeepPart(tris, 3, 7));
}

UTEST(sequel_parts, a_vertex_no_triangle_has_is_no_part) {
  sequel_triangle tris[] = { Triangle(0, 1, 2) };

  ASSERT_EQ(0, SequelKeepPart(tris, 1, 9));
}

UTEST(sequel_parts, a_triangle_naming_a_vertex_past_the_most_a_frame_has_is_no_part) {
  sequel_triangle tris[] = { Triangle(5, 6, SEQUEL_FRAME_VERTICES_MAX), Triangle(5, 6, 7) };

  ASSERT_EQ(1, SequelKeepPart(tris, 2, 6));
  ASSERT_EQ(7, tris[0].vertices[2]);
}

UTEST(sequel_parts, a_face_towards_the_light_is_brighter_than_one_away) {
  static const uint8_t up[3] = { 128, 128, 255 }, down[3] = { 128, 128, 0 };
  uint8_t lit[3], dark[3];

  SequelLitColour(up, pink, lit);
  SequelLitColour(down, pink, dark);
  ASSERT_GT(lit[0], dark[0]);
}

UTEST(sequel_parts, a_lit_face_keeps_the_lights_hue) {
  static const uint8_t up[3] = { 128, 128, 255 };
  uint8_t lit[3];

  SequelLitColour(up, pink, lit);
  EXPECT_NEAR(lit[0] / 2, lit[1], 1);
  EXPECT_EQ(0, lit[2]);
}

UTEST(sequel_parts, a_face_away_from_the_light_isnt_black) {
  static const uint8_t down[3] = { 128, 128, 0 };
  uint8_t dark[3] = { 0, 0, 0 };

  SequelLitColour(down, pink, dark);
  ASSERT_GT(dark[0], 0);
}

UTEST(sequel_parts, a_crystal_is_drawn_whole_and_lit) {
  const sequel_change *change;

  change = SequelChange(NSStringToEID("Cry1G"));
  ASSERT_TRUE(change != 0);
  EXPECT_EQ(SEQUEL_WHOLE, change->part);
  EXPECT_GT(change->light[0], 0);
}

UTEST(sequel_parts, polars_idle_is_centred_where_he_stands_still) {
  ASSERT_EQ(48, SequelCentredFrame(NSStringToEID("Cb9tV")));
}

UTEST(sequel_parts, any_other_animation_is_centred_by_its_first_frame) {
  ASSERT_EQ(0, SequelCentredFrame(NSStringToEID("Cf1tV")));
}

UTEST(sequel_parts, any_other_model_is_drawn_as_its_stored) {
  ASSERT_TRUE(SequelChange(NSStringToEID("Cr10G")) == 0);
}
