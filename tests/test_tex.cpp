#include "utest.h"
#include "pc/gfx/tex.h"

static texinfo a_texture(void) {
  texinfo t;

  memset(&t, 0, sizeof(t));
  t.type = 1;
  t.tpage = 0x1235;
  t.uv_idx = 37;
  t.segment = 2;
  t.offs_x = 4;
  t.offs_y = 16;
  t.clut_x = 4;
  return t;
}

UTEST(tex, polygons_tinted_differently_share_a_texture) {
  texinfo a = a_texture(), b = a_texture();

  b.r = 0x80;
  b.g = 0x40;
  ASSERT_TRUE(TexturesShareRegion(&a, &b));
}

UTEST(tex, a_culled_and_an_unculled_polygon_share_a_texture) {
  texinfo a = a_texture(), b = a_texture();

  b.no_cull = 1;
  ASSERT_TRUE(TexturesShareRegion(&a, &b));
}

UTEST(tex, textures_with_different_palettes_are_different) {
  texinfo a = a_texture(), b = a_texture();

  b.clut_x = 1;
  ASSERT_FALSE(TexturesShareRegion(&a, &b));
}

UTEST(tex, textures_in_different_places_are_different) {
  texinfo a = a_texture(), b = a_texture();

  b.offs_y = 8;
  ASSERT_FALSE(TexturesShareRegion(&a, &b));
}

UTEST(tex, textures_of_different_shapes_are_different) {
  texinfo a = a_texture(), b = a_texture();

  b.uv_idx = 62;
  ASSERT_FALSE(TexturesShareRegion(&a, &b));
}

UTEST(tex, textures_blended_differently_are_different) {
  texinfo a = a_texture(), b = a_texture();

  b.semi_trans = 1;
  ASSERT_FALSE(TexturesShareRegion(&a, &b));
}

UTEST(tex, textures_from_different_pages_are_different) {
  texinfo a = a_texture(), b = a_texture();

  b.tpage = 0x1237;
  ASSERT_FALSE(TexturesShareRegion(&a, &b));
}

UTEST(tex, textures_at_one_corner_with_other_uv_regions_go_in_other_cache_slots) {
  texinfo a = a_texture(), b = a_texture();

  b.uv_idx = a.uv_idx + 1;
  ASSERT_NE(TextureRegionHash(&a), TextureRegionHash(&b));
}

UTEST(tex, a_regions_cache_slot_is_in_the_table) {
  texinfo t = a_texture();

  t.uv_idx = 1023;
  t.color_mode = 3;
  t.segment = 3;
  t.offs_x = 31;
  t.offs_y = 31;
  ASSERT_LT(TextureRegionHash(&t), 0x8000u);
}

static rect2 Rect(int x, int y, int w, int h) {
  rect2 r;

  r.x = x; r.y = y; r.w = w; r.h = h;
  return r;
}

static dim2 Atlas(void) {
  dim2 d;

  d.w = 256; d.h = 128;
  return d;
}

UTEST(tex, an_atlas_first_changed_is_changed_where_the_change_is) {
  rect2 area = TextureChangedArea(Rect(0, 0, 0, 0), 0, Rect(10, 20, 30, 40), Atlas());

  ASSERT_EQ(10, area.x);
  ASSERT_EQ(20, area.y);
  ASSERT_EQ(30u, area.w);
  ASSERT_EQ(40u, area.h);
}

UTEST(tex, an_atlas_changed_twice_is_changed_over_both) {
  rect2 area = TextureChangedArea(Rect(10, 20, 30, 40), 1, Rect(100, 5, 10, 10), Atlas());

  ASSERT_EQ(10, area.x);
  ASSERT_EQ(5, area.y);
  ASSERT_EQ(100u, area.w);
  ASSERT_EQ(55u, area.h);
}

UTEST(tex, a_change_past_the_atlas_is_cut_to_it) {
  rect2 area = TextureChangedArea(Rect(0, 0, 0, 0), 0, Rect(240, 100, 64, 64), Atlas());

  ASSERT_EQ(16u, area.w);
  ASSERT_EQ(28u, area.h);
}

UTEST(tex, a_change_wholly_past_the_atlas_changes_nothing) {
  rect2 area = TextureChangedArea(Rect(0, 0, 0, 0), 0, Rect(300, 0, 16, 16), Atlas());

  ASSERT_EQ(0u, area.w);
}

/* how far off a uv worked out across a polygon can be from rounding, in texels: far more than it ever is */
#define UV_ROUNDING 0.001f

UTEST(tex, a_uv_at_a_textures_first_texel_stays_in_that_texel_when_rounded_down) {
  ASSERT_EQ(40, (int)(TextureUvOfTexel(40) - UV_ROUNDING));
}

UTEST(tex, a_uv_at_a_textures_last_texel_stays_in_that_texel_when_rounded_up) {
  ASSERT_EQ(71, (int)(TextureUvOfTexel(71) + UV_ROUNDING));
}
