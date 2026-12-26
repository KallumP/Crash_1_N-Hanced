#include "utest.h"
#include <SDL2/SDL.h>
#include "pc/shadow_outline.h"

UTEST(shadow_outline, a_players_shadow_is_outlined) {
  ASSERT_TRUE(ShadowOutlined(1, "ShadC", 1));
}

UTEST(shadow_outline, a_shadow_isnt_outlined_with_the_setting_off) {
  ASSERT_FALSE(ShadowOutlined(0, "ShadC", 1));
}

UTEST(shadow_outline, an_enemys_shadow_isnt_outlined) {
  ASSERT_FALSE(ShadowOutlined(1, "ShadC", 0));
}

UTEST(shadow_outline, only_a_shadow_is_outlined) {
  ASSERT_FALSE(ShadowOutlined(1, "WillC", 1));
}

/* a shadow: a square in the floor plane (y 128), its corners 40 from its middle at 128, 128 */
#define SHADOW_WORDS ((sizeof(svtx_frame) + 4*sizeof(svtx_vertex) + 3) / 4)
#define RING_WORDS ((sizeof(svtx_frame) + SHADOW_OUTLINE_RING_VERTICES*sizeof(svtx_vertex) + 3) / 4)

static uint32_t shadow_words[SHADOW_WORDS], ring_words[RING_WORDS];
static svtx_frame *shadow = reinterpret_cast<svtx_frame*>(shadow_words);
static svtx_frame *ring = reinterpret_cast<svtx_frame*>(ring_words);
static tgeo_polygon ring_polys[SHADOW_OUTLINE_RING_POLYS];

static void Shadow(void) {
  static const uint8_t corners[4][2] = { { 88, 88 }, { 168, 88 }, { 168, 168 }, { 88, 168 } };
  int i;

  memset(shadow_words, 0, sizeof(shadow_words));
  shadow->length = 4;
  shadow->x = 5; shadow->y = 6; shadow->z = 7;
  for (i=0;i<4;i++) {
    shadow->vertices[i].x = corners[i][0];
    shadow->vertices[i].y = 128;
    shadow->vertices[i].z = corners[i][1];
  }
}

static int Distance(const svtx_vertex *v) {
  int dx, dz;

  dx = v->x - 128;
  dz = v->z - 128;
  return (int)(SDL_sqrt(dx*dx + dz*dz) + 0.5);
}

UTEST(shadow_outline, the_outline_is_a_ring_round_the_shadows_middle_in_its_plane) {
  int i;

  Shadow();
  ShadowOutlineRing(shadow, ring, ring_polys);
  ASSERT_EQ(5, ring->x);
  ASSERT_EQ(6, ring->y);
  ASSERT_EQ(7, ring->z);
  ASSERT_EQ(SHADOW_OUTLINE_RING_VERTICES, (int)ring->length);
  for (i=0;i<SHADOW_OUTLINE_RING_VERTICES;i++)
    ASSERT_EQ(128, ring->vertices[i].y);
}

UTEST(shadow_outline, the_ring_is_a_thin_line_under_half_way_to_the_shadows_corners) {
  Shadow(); /* its corners 57 from its middle */
  ShadowOutlineRing(shadow, ring, ring_polys);
  ASSERT_EQ(25, Distance(&ring->vertices[0])); /* 45%, its vertices rounded to whole units */
  ASSERT_EQ(29, Distance(&ring->vertices[1])); /* 52% */
}

UTEST(shadow_outline, the_rings_polygons_join_each_inner_and_outer_pair_to_the_next) {
  Shadow();
  ShadowOutlineRing(shadow, ring, ring_polys);
  ASSERT_EQ(0, ring_polys[0].a_idx / (int)sizeof(svtx_vertex));
  ASSERT_EQ(1, ring_polys[0].b_idx / (int)sizeof(svtx_vertex));
  ASSERT_EQ(2, ring_polys[0].c_idx / (int)sizeof(svtx_vertex));
  ASSERT_EQ(0, ring_polys[SHADOW_OUTLINE_RING_POLYS-1].c_idx / (int)sizeof(svtx_vertex)); /* round to the start */
}

UTEST(shadow_outline, the_ring_is_a_faint_yellow_added_to_the_floor_seen_from_both_sides) {
  uint32_t words[(sizeof(tgeo_header) + sizeof(tgeo_texinfo) + 3) / 4];
  tgeo_header *header;

  header = reinterpret_cast<tgeo_header*>(words);
  ShadowOutlineHeader(header, 8000);
  ASSERT_EQ((uint32_t)SHADOW_OUTLINE_RING_POLYS, header->poly_count);
  ASSERT_EQ(8000, header->scale_x);
  ASSERT_EQ(0, (int)header->texinfos[0].type);
  ASSERT_EQ(1, (int)header->texinfos[0].no_cull);
  ASSERT_EQ(SHADOW_OUTLINE_R, (int)header->texinfos[0].r);
  ASSERT_EQ(SHADOW_OUTLINE_G, (int)header->texinfos[0].g);
  ASSERT_EQ(SHADOW_OUTLINE_B, (int)header->texinfos[0].b);
  ASSERT_EQ(1, (int)header->texinfos[0].semi_trans); /* added */
  ASSERT_TRUE(header->texinfos[0].r < 0x80); /* dim, so it's faint on the floor */
}
