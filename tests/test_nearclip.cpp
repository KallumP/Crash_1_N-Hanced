#include "utest.h"
#include "pc/gfx/nearclip.h"

#define NEAR 100

static near_clip_vertex Corner(int32_t x, int32_t y, int32_t z) {
  near_clip_vertex corner = { 0 };

  corner.pos.x = x;
  corner.pos.y = y;
  corner.pos.z = z;
  return corner;
}

UTEST(nearclip, a_triangle_wholly_past_the_near_plane_is_kept_as_it_is) {
  near_clip_vertex in[3] = { Corner(0, 0, 200), Corner(50, 0, 300), Corner(0, 50, 400) };
  near_clip_vertex out[NEAR_CLIP_VERTICES_MAX];

  ASSERT_EQ(3, NearClipTriangle(in, NEAR, out));
  ASSERT_EQ(200, out[0].pos.z);
  ASSERT_EQ(300, out[1].pos.z);
  ASSERT_EQ(400, out[2].pos.z);
}

UTEST(nearclip, a_triangle_wholly_nearer_than_the_near_plane_is_dropped) {
  near_clip_vertex in[3] = { Corner(0, 0, 50), Corner(50, 0, -300), Corner(0, 50, 99) };
  near_clip_vertex out[NEAR_CLIP_VERTICES_MAX];

  ASSERT_EQ(0, NearClipTriangle(in, NEAR, out));
}

UTEST(nearclip, a_triangle_with_one_corner_too_near_loses_it_for_two_on_the_near_plane) {
  near_clip_vertex in[3] = { Corner(0, 0, 0), Corner(100, 0, 200), Corner(0, 100, 200) };
  near_clip_vertex out[NEAR_CLIP_VERTICES_MAX];

  ASSERT_EQ(4, NearClipTriangle(in, NEAR, out));
  ASSERT_EQ(NEAR, out[0].pos.z);
  ASSERT_EQ(200, out[1].pos.z);
  ASSERT_EQ(200, out[2].pos.z);
  ASSERT_EQ(NEAR, out[3].pos.z);
}

UTEST(nearclip, a_triangle_with_two_corners_too_near_keeps_its_tip) {
  near_clip_vertex in[3] = { Corner(0, 0, 200), Corner(100, 0, 0), Corner(0, 100, 0) };
  near_clip_vertex out[NEAR_CLIP_VERTICES_MAX];

  ASSERT_EQ(3, NearClipTriangle(in, NEAR, out));
  ASSERT_EQ(200, out[0].pos.z);
  ASSERT_EQ(NEAR, out[1].pos.z);
  ASSERT_EQ(NEAR, out[2].pos.z);
}

UTEST(nearclip, a_corner_on_the_near_plane_is_where_its_edge_crosses_it) {
  near_clip_vertex in[3] = { Corner(0, 0, 200), Corner(100, 40, 0), Corner(0, 100, 0) };
  near_clip_vertex out[NEAR_CLIP_VERTICES_MAX];

  NearClipTriangle(in, NEAR, out);
  ASSERT_EQ(50, out[1].pos.x);
  ASSERT_EQ(20, out[1].pos.y);
}

UTEST(nearclip, a_corner_on_the_near_plane_has_the_colour_part_way_along_its_edge) {
  near_clip_vertex in[3] = { Corner(0, 0, 200), Corner(100, 0, 0), Corner(0, 100, 0) };
  near_clip_vertex out[NEAR_CLIP_VERTICES_MAX];

  in[0].color.r = 200;
  in[1].color.r = 100;
  NearClipTriangle(in, NEAR, out);
  ASSERT_EQ(150, out[1].color.r);
}

UTEST(nearclip, a_corner_on_the_near_plane_has_its_edges_texture_place_there) {
  near_clip_vertex in[3] = { Corner(0, 0, 200), Corner(100, 0, 0), Corner(0, 100, 0) };
  near_clip_vertex out[NEAR_CLIP_VERTICES_MAX];

  in[0].uv.x = 0.0f;
  in[1].uv.x = 1.0f;
  NearClipTriangle(in, NEAR, out);
  ASSERT_NEAR(0.5f, out[1].uv.x, 0.001f);
}

UTEST(nearclip, a_point_is_seen_further_from_the_middle_of_the_screen_the_nearer_it_is) {
  vec far_point = { .x = 100, .y = -50, .z = 400 };
  vec near_point = { .x = 100, .y = -50, .z = 200 };
  vec2 screen = { .x = 0, .y = 0 };
  vec seen_far, seen_near;

  seen_far = NearClipProject(&far_point, 320, &screen);
  seen_near = NearClipProject(&near_point, 320, &screen);
  ASSERT_EQ(80, seen_far.x);
  ASSERT_EQ(-40, seen_far.y);
  ASSERT_EQ(160, seen_near.x);
  ASSERT_EQ(-80, seen_near.y);
}

UTEST(nearclip, a_seen_point_keeps_its_depth_and_is_moved_by_the_screens_offset) {
  vec point = { .x = 100, .y = -50, .z = 400 };
  vec2 screen = { .x = 5, .y = 7 };
  vec seen;

  seen = NearClipProject(&point, 320, &screen);
  ASSERT_EQ(85, seen.x);
  ASSERT_EQ(-33, seen.y);
  ASSERT_EQ(400, seen.z);
}

UTEST(nearclip, a_point_at_the_far_side_of_the_longest_level_is_seen_where_it_is) {
  vec point = { .x = 266000, .y = -266000, .z = 200 };
  vec2 screen = { .x = 0, .y = 0 };
  vec seen;

  seen = NearClipProject(&point, 320, &screen);
  ASSERT_EQ(425600, seen.x);
  ASSERT_EQ(-425600, seen.y);
}
