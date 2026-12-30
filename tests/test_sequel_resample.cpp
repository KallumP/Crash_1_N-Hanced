#include <string.h>
#include "utest.h"
#include "pc/sequel_names.h"
#include "pc/sequel_resample.h"
#include "pc/standin_model.h"
#include "pc/gfx/uvmap.h"

#define ROW_BYTES   512
#define PALETTE_ROW 100

static tpage source;
static uint8_t texture[SEQUEL_TEXTURE_SIZE];
static sequel_own_pages own;
static texinfo info;

static eid_t Name(const char *name) { return NSStringToEID((char*)name); }

/* a texture of 4-bit texels, each its place across plus its row, and its palette's colours 0x100 on from their places */
static void Source(void) {
  uint16_t colour;
  int i;

  for (i=0;i<ROW_BYTES*64;i++)
    source.data[i] = ((2*i + i/ROW_BYTES) & 0xF) | (((2*i + 1 + i/ROW_BYTES) & 0xF) << 4);
  for (i=0;i<16;i++) {
    colour = 0x100 + i;
    memcpy(&source.data[PALETTE_ROW*ROW_BYTES + 32 + 2*i], &colour, 2);
  }
  SequelFreeOwnPages(&own);
  memset(&own, 0, sizeof(own));
  own.model = Name("Si1aG");
  own.game = STANDIN_CRASH_3;
}

static void Points(int u0, int v0, int u1, int v1, int u2, int v2) {
  memset(texture, 0, sizeof(texture));
  texture[0] = u0; texture[1] = v0; texture[4] = u1; texture[5] = v1; texture[8] = u2; texture[9] = v2;
  texture[2] = 1 | ((PALETTE_ROW & 3) << 6);
  texture[3] = PALETTE_ROW >> 2;
}

static int Resample(void) {
  sequel_model model;
  sequel_triangle tri;

  memset(&model, 0, sizeof(model));
  memset(&tri, 0, sizeof(tri));
  model.textures = texture;
  model.texture_count = 1;
  tri.uv_points[1] = 1;
  tri.uv_points[2] = 2;
  return SequelResample(&own, &source, &model, &tri, &info);
}

/* the texel its triangle's corner shows */
static int CornerTexel(int corner) {
  int x, y, byte;

  if (!own.count) { return -1; }
  x = (info.segment*32 + info.offs_x) * 8 + uv_map[info.uv_idx][corner].x;
  y = info.offs_y*4 + uv_map[info.uv_idx][corner].y;
  byte = own.pages[0].page->data[y*ROW_BYTES + x/2];
  return x & 1 ? byte >> 4 : byte & 0xF;
}

static int SourceTexel(int x, int y) { return (x + y) & 0xF; }

/* the same, for a texture of texel_bytes a texel: its first byte's place on its new page */
static const uint8_t *CornerBytes(int corner, int texel_bytes) {
  int x, y;

  x = (info.segment*32 + info.offs_x) * 4 + uv_map[info.uv_idx][corner].x*texel_bytes;
  y = info.offs_y*4 + uv_map[info.uv_idx][corner].y;
  return &own.pages[0].page->data[y*ROW_BYTES + x];
}

UTEST(sequel_resample, a_texture_is_as_wide_as_the_next_size_up) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  ASSERT_EQ(15, uv_map[info.uv_idx][1].x);
}

UTEST(sequel_resample, a_texture_is_as_tall_as_the_next_size_up) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  ASSERT_EQ(7, uv_map[info.uv_idx][2].y);
}

UTEST(sequel_resample, a_texture_wider_than_64_texels_is_shrunk_to_64) {
  Source();
  Points(10, 20, 110, 20, 10, 25);
  ASSERT_TRUE(Resample());
  ASSERT_EQ(63, uv_map[info.uv_idx][1].x);
}

UTEST(sequel_resample, a_texture_of_one_texel_is_4_a_side) {
  Source();
  Points(10, 20, 10, 20, 10, 20);
  ASSERT_TRUE(Resample());
  ASSERT_EQ(3, uv_map[info.uv_idx][1].x);
}

UTEST(sequel_resample, each_corner_shows_its_own_texel) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  Resample();
  EXPECT_EQ(SourceTexel(10, 20), CornerTexel(0));
  EXPECT_EQ(SourceTexel(23, 20), CornerTexel(1));
  EXPECT_EQ(SourceTexel(10, 25), CornerTexel(2));
}

UTEST(sequel_resample, a_slanted_triangles_corners_show_their_own_texels) {
  Source();
  Points(12, 3, 31, 9, 7, 28);
  Resample();
  EXPECT_EQ(SourceTexel(12, 3), CornerTexel(0));
  EXPECT_EQ(SourceTexel(31, 9), CornerTexel(1));
  EXPECT_EQ(SourceTexel(7, 28), CornerTexel(2));
}

UTEST(sequel_resample, a_texture_in_a_later_segment_is_read_from_it) {
  Source();
  Points(12, 3, 31, 9, 7, 28);
  texture[6] = 1;
  source.data[3*ROW_BYTES + (256 + 12)/2] = 0x0B;
  Resample();
  ASSERT_EQ(0xB, CornerTexel(0));
}

UTEST(sequel_resample, an_8_bit_textures_corners_show_their_own_texels) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  texture[6] = 1 << 7;
  source.data[20*ROW_BYTES + 23] = 0xC7;
  source.data[25*ROW_BYTES + 10] = 0x3E;
  ASSERT_TRUE(Resample());
  EXPECT_EQ(0xC7, *CornerBytes(1, 1));
  EXPECT_EQ(0x3E, *CornerBytes(2, 1));
}

UTEST(sequel_resample, an_8_bit_textures_whole_palette_goes_with_it) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  texture[6] = 1 << 7;
  source.data[PALETTE_ROW*ROW_BYTES + ROW_BYTES - 1] = 0xA5;
  ASSERT_TRUE(Resample());
  ASSERT_EQ(0, memcmp(&source.data[PALETTE_ROW*ROW_BYTES], &own.pages[0].page->data[info.clut_y*ROW_BYTES], ROW_BYTES));
}

UTEST(sequel_resample, a_16_bit_textures_corners_show_their_own_texels) {
  const uint8_t texel[2] = { 0x34, 0x12 };

  Source();
  Points(10, 20, 23, 20, 10, 25);
  texture[7] = 1;
  memcpy(&source.data[20*ROW_BYTES + 2*23], texel, sizeof(texel));
  ASSERT_TRUE(Resample());
  ASSERT_EQ(0, memcmp(texel, CornerBytes(1, 2), sizeof(texel)));
}

UTEST(sequel_resample, a_texture_drawn_in_another_palette_has_that_one) {
  uint16_t colour = 0x7ABC;

  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  texture[2] = 2 | ((PALETTE_ROW & 3) << 6); /* the next 16 colours along */
  memcpy(&source.data[PALETTE_ROW*ROW_BYTES + 64], &colour, sizeof(colour));
  ASSERT_TRUE(Resample());
  ASSERT_EQ(0, memcmp(&colour, &own.pages[0].page->data[info.clut_y*ROW_BYTES + info.clut_x*32], sizeof(colour)));
}

UTEST(sequel_resample, its_palette_goes_with_it) {
  uint16_t colour;

  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  memcpy(&colour, &own.pages[0].page->data[info.clut_y*ROW_BYTES + info.clut_x*32 + 2*5], 2);
  ASSERT_EQ(0x105, colour);
}

UTEST(sequel_resample, a_page_keeps_its_header) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  EXPECT_EQ(MAGIC_PAGE, own.pages[0].page->magic);
  EXPECT_EQ(TEXTURE_PAGE_TYPE, own.pages[0].page->type);
  EXPECT_EQ(SequelOwnPageName(own.model, own.game, 0), own.pages[0].page->eid);
}

UTEST(sequel_resample, a_textures_info_names_its_new_page) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  Resample();
  ASSERT_EQ(SequelOwnPageName(own.model, own.game, 0), info.tpage);
}

UTEST(sequel_resample, a_models_own_pages_have_a_name_each) {
  ASSERT_NE(SequelOwnPageName(Name("Si1aG"), STANDIN_CRASH_3, 0), SequelOwnPageName(Name("Si1aG"), STANDIN_CRASH_3, 1));
}

UTEST(sequel_resample, each_games_own_pages_have_their_own_names) {
  ASSERT_NE(SequelOwnPageName(Name("Si1aG"), STANDIN_CRASH_2, 0), SequelOwnPageName(Name("Si1aG"), STANDIN_CRASH_3, 0));
}

UTEST(sequel_resample, how_its_blended_is_kept) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  texture[6] = 1 << 5;
  ASSERT_TRUE(Resample());
  ASSERT_EQ(1, info.semi_trans);
}

UTEST(sequel_resample, two_textures_dont_overlap) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  Resample();
  Points(30, 21, 43, 21, 30, 26);
  Resample();
  ASSERT_EQ(SourceTexel(30, 21), CornerTexel(0));
}

UTEST(sequel_resample, a_texture_a_full_page_has_no_room_for_is_on_another) {
  int i;

  Source();
  for (i=0;i<32;i++) {
    Points(i, 0, 60 + i, 0, i, 60);
    ASSERT_TRUE(Resample());
  }
  ASSERT_EQ(2, own.count);
}

UTEST(sequel_resample, a_texture_whose_palette_doesnt_fit_a_page_takes_none_of_it) {
  static uint8_t taken[SEQUEL_BLOCK_ROWS][SEQUEL_BLOCKS_ACROSS];
  sequel_own_page *first = &own.pages[0];

  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  memset(first->palette_taken[0], 1, 4*sizeof(first->palette_taken[0])); /* the row of blocks for palettes, full */
  first->taken[1][0] = 1; /* and the next has a texture, so is none's */
  memcpy(taken, first->taken, sizeof(taken));
  source.data[PALETTE_ROW*ROW_BYTES + 32]++; /* another palette */
  Points(30, 21, 43, 21, 30, 26);
  ASSERT_TRUE(Resample());
  EXPECT_EQ(SequelOwnPageName(own.model, own.game, 1), info.tpage);
  EXPECT_EQ(0, memcmp(taken, first->taken, sizeof(taken)));
}

UTEST(sequel_resample, a_texture_isnt_resampled_once_every_page_is_full) {
  int i;

  Source();
  for (i=0;i<16*SEQUEL_OWN_PAGES_MAX;i++) {
    Points(i, 0, 60 + i, 0, i, 60);
    ASSERT_TRUE(Resample());
  }
  Points(i, 0, 60 + i, 0, i, 60);
  ASSERT_FALSE(Resample());
}

UTEST(sequel_resample, a_texture_drawn_twice_is_placed_once) {
  texinfo first;

  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  first = info;
  ASSERT_TRUE(Resample());
  ASSERT_EQ(0, memcmp(&first, &info, sizeof(info)));
}

UTEST(sequel_resample, a_texture_just_over_a_size_is_shrunk_to_it) {
  Source();
  Points(10, 20, 26, 20, 10, 25);
  ASSERT_TRUE(Resample());
  ASSERT_EQ(15, uv_map[info.uv_idx][1].x);
}

UTEST(sequel_resample, a_squares_two_halves_share_its_place) {
  texinfo first;

  Source();
  Points(10, 20, 23, 20, 10, 25);
  ASSERT_TRUE(Resample());
  first = info;
  Points(23, 25, 10, 25, 23, 20);
  ASSERT_TRUE(Resample());
  EXPECT_EQ(first.segment*32 + first.offs_x, info.segment*32 + info.offs_x);
  EXPECT_EQ(first.offs_y, info.offs_y);
}

UTEST(sequel_resample, a_squares_other_half_shows_its_own_corners) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  Resample();
  Points(23, 25, 10, 25, 23, 20);
  Resample();
  EXPECT_EQ(SourceTexel(23, 25), CornerTexel(0));
  EXPECT_EQ(SourceTexel(10, 25), CornerTexel(1));
  EXPECT_EQ(SourceTexel(23, 20), CornerTexel(2));
}

UTEST(sequel_resample, a_texture_in_colour_mode_3_isnt_resampled) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  texture[6] = 1 << 7;
  texture[7] = 1;
  ASSERT_FALSE(Resample());
}

UTEST(sequel_resample, a_texture_whose_palette_is_past_its_page_isnt_resampled) {
  Source();
  Points(10, 20, 23, 20, 10, 25);
  texture[3] = 128 >> 2;
  ASSERT_FALSE(Resample());
}
