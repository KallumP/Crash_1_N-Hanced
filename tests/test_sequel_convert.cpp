#include <string.h>
#include "utest.h"
#include "pc/sequel_convert.h"
#include "pc/gfx/uvmap.h"

static uint8_t textures[2][SEQUEL_TEXTURE_SIZE];

typedef struct {
  int u[3], v[3];
  int color_mode, segment, blend, page, clut_x, clut_y;
} texture;

static texture Square(void) {
  texture t = { { 16, 47, 16 }, { 32, 32, 63 }, 0, 0, 0, 0, 0, 0 };
  return t;
}

static void Put(const texture *t) {
  uint8_t *at;

  at = textures[0];
  memset(at, 0, SEQUEL_TEXTURE_SIZE);
  at[0] = t->u[0]; at[1] = t->v[0];
  at[2] = t->clut_x | ((t->clut_y & 3) << 6);
  at[3] = t->clut_y >> 2;
  at[4] = t->u[1]; at[5] = t->v[1];
  at[6] = t->segment | (t->blend << 5) | ((t->color_mode & 1) << 7);
  at[7] = (t->color_mode >> 1) | (t->page << 2);
  at[8] = t->u[2]; at[9] = t->v[2];
}

static sequel_model Model(void) {
  sequel_model model;

  memset(&model, 0, sizeof(model));
  model.textures = textures[0];
  model.texture_count = 2;
  model.pages[0] = 0x1111;
  model.pages[1] = 0x2223;
  model.page_count = 2;
  return model;
}

static sequel_triangle Triangle(void) {
  sequel_triangle tri;

  memset(&tri, 0, sizeof(tri));
  tri.uv_points[0] = 0; tri.uv_points[1] = 1; tri.uv_points[2] = 2;
  return tri;
}

/* its texture's info, for a triangle of the texture t */
static int Converted(const texture *t, texinfo *info) {
  sequel_model model = Model();
  sequel_triangle tri = Triangle();

  Put(t);
  return SequelTexinfo(&model, &tri, info);
}

UTEST(sequel_convert, a_textured_triangles_info_is_textured) {
  texture t = Square();
  texinfo info;

  ASSERT_TRUE(Converted(&t, &info));
  ASSERT_EQ(1, info.type);
}

UTEST(sequel_convert, a_textures_page_is_its_models_page_it_numbers) {
  texture t = Square();
  texinfo info;

  t.page = 1;
  Converted(&t, &info);
  ASSERT_EQ(0x2223u, info.tpage);
}

UTEST(sequel_convert, a_textures_colour_mode_is_kept) {
  texture t = Square();
  texinfo info;

  t.color_mode = 2;
  t.u[0] = t.u[2] = 2; t.u[1] = 33;
  Converted(&t, &info);
  ASSERT_EQ(2, info.color_mode);
}

UTEST(sequel_convert, a_texture_in_colour_mode_3_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.color_mode = 3;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_textures_segment_is_kept) {
  texture t = Square();
  texinfo info;

  t.segment = 3;
  ASSERT_TRUE(Converted(&t, &info));
  ASSERT_EQ(3, info.segment);
}

UTEST(sequel_convert, a_texture_past_the_last_segment_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.segment = 4;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_textures_left_is_in_words_of_its_colour_mode) {
  texture t = Square();
  texinfo info;

  Converted(&t, &info);
  ASSERT_EQ(16 / 8, info.offs_x);
}

UTEST(sequel_convert, a_16_bit_textures_left_is_in_words_of_2_texels) {
  texture t = Square();
  texinfo info;

  t.color_mode = 2;
  t.u[0] = t.u[2] = 6; t.u[1] = 37;
  Converted(&t, &info);
  ASSERT_EQ(6 / 2, info.offs_x);
}

UTEST(sequel_convert, a_textures_top_is_in_fours_of_rows) {
  texture t = Square();
  texinfo info;

  Converted(&t, &info);
  ASSERT_EQ(32 / 4, info.offs_y);
}

UTEST(sequel_convert, a_textures_corners_are_its_region_and_corner_order) {
  texture t = Square();
  texinfo info;

  t.v[2] = 47;
  Converted(&t, &info);
  ASSERT_EQ(0, uv_map[info.uv_idx][0].x);
  ASSERT_EQ(31, uv_map[info.uv_idx][1].x);
  ASSERT_EQ(15, uv_map[info.uv_idx][2].y);
  ASSERT_EQ(0, uv_map[info.uv_idx][2].x);
}

UTEST(sequel_convert, a_triangle_drawn_back_to_front_has_its_corners_back_to_front) {
  sequel_model model = Model();
  sequel_triangle tri = Triangle();
  texture t = Square();
  texinfo info;

  Put(&t);
  tri.uv_points[0] = 2; tri.uv_points[2] = 0;
  SequelTexinfo(&model, &tri, &info);
  ASSERT_EQ(0, uv_map[info.uv_idx][0].x);
  ASSERT_EQ(31, uv_map[info.uv_idx][0].y);
  ASSERT_EQ(0, uv_map[info.uv_idx][2].y);
}

UTEST(sequel_convert, a_textures_palette_is_kept) {
  texture t = Square();
  texinfo info;

  t.clut_x = 9; t.clut_y = 101;
  Converted(&t, &info);
  ASSERT_EQ(9, info.clut_x);
  ASSERT_EQ(101, info.clut_y);
}

UTEST(sequel_convert, a_textures_blending_is_kept) {
  texture t = Square();
  texinfo info;

  t.blend = 1;
  Converted(&t, &info);
  ASSERT_EQ(1, info.semi_trans);
}

UTEST(sequel_convert, a_two_sided_triangle_isnt_culled) {
  sequel_model model = Model();
  sequel_triangle tri = Triangle();
  texture t = Square();
  texinfo info;

  Put(&t);
  tri.two_sided = 1;
  SequelTexinfo(&model, &tri, &info);
  ASSERT_EQ(1, info.no_cull);
}

UTEST(sequel_convert, a_triangles_vertex_colours_are_shown_as_they_are) {
  texture t = Square();
  texinfo info;

  Converted(&t, &info);
  ASSERT_EQ(SEQUEL_TINT, info.t1);
  ASSERT_EQ(SEQUEL_TINT, info.t3);
}

UTEST(sequel_convert, an_untextured_triangle_is_solid_colour) {
  sequel_model model = Model();
  sequel_triangle tri = Triangle();
  texinfo info;

  tri.texture = SEQUEL_NO_TEXTURE;
  ASSERT_TRUE(SequelTexinfo(&model, &tri, &info));
  ASSERT_EQ(0, info.type);
  ASSERT_EQ(3, info.semi_trans);
  ASSERT_EQ(SEQUEL_TINT, info.t2);
}

UTEST(sequel_convert, a_texture_of_a_width_crash_1_has_no_region_for_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.u[1] = 45;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_over_64_texels_wide_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.u[0] = t.u[2] = 0; t.u[1] = 127;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_under_4_texels_tall_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.v[2] = 33;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_off_a_word_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.u[0] = t.u[2] = 17; t.u[1] = 48;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_off_a_fourth_row_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.v[0] = t.v[1] = 34; t.v[2] = 65;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_of_a_page_its_model_hasnt_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.page = 2;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_with_a_palette_below_its_page_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.clut_y = 128;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_with_its_pages_last_palette_is_converted) {
  texture t = Square();
  texinfo info;

  t.clut_y = 127;
  ASSERT_TRUE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_at_its_segments_last_word_is_converted) {
  texture t = Square();
  texinfo info;

  t.color_mode = 1;
  t.u[0] = t.u[2] = 124; t.u[1] = 155;
  ASSERT_TRUE(Converted(&t, &info));
  ASSERT_EQ(31, info.offs_x);
}

UTEST(sequel_convert, a_texture_past_its_segments_last_word_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.color_mode = 1;
  t.u[0] = t.u[2] = 128; t.u[1] = 159;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_at_its_pages_last_fourth_row_is_converted) {
  texture t = Square();
  texinfo info;

  t.v[0] = t.v[1] = 124; t.v[2] = 127;
  t.u[1] = 19;
  ASSERT_TRUE(Converted(&t, &info));
  ASSERT_EQ(31, info.offs_y);
}

UTEST(sequel_convert, a_texture_past_its_pages_last_fourth_row_isnt_converted) {
  texture t = Square();
  texinfo info;

  t.v[0] = t.v[1] = 128; t.v[2] = 131;
  t.u[1] = 19;
  ASSERT_FALSE(Converted(&t, &info));
}

UTEST(sequel_convert, a_texture_whose_corners_share_one_isnt_converted) {
  sequel_model model = Model();
  sequel_triangle tri = Triangle();
  texture t = Square();
  texinfo info;

  t.u[2] = 47;
  t.v[2] = 32;
  Put(&t);
  ASSERT_FALSE(SequelTexinfo(&model, &tri, &info));
}
