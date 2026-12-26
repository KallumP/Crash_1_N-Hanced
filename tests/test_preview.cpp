#include "utest.h"
#include "pc/preview.h"

#define PREVIEW_VERTICES 4
#define PREVIEW_FRAME_WORDS ((sizeof(svtx_frame) + PREVIEW_VERTICES*sizeof(svtx_vertex) + 3) / 4)
#define PREVIEW_HEADER_WORDS ((sizeof(tgeo_header) + 2*sizeof(tgeo_texinfo) + 3) / 4)

static uint32_t frame_words[PREVIEW_FRAME_WORDS], header_words[PREVIEW_HEADER_WORDS];
static svtx_frame *frame = reinterpret_cast<svtx_frame*>(frame_words);
static tgeo_header *header = reinterpret_cast<tgeo_header*>(header_words);
static tgeo_polygon polys[2];

static void Vertex(int idx, uint8_t x, uint8_t y, uint8_t z, int8_t nx, int8_t ny, int8_t nz) {
  frame->vertices[idx].x = x; frame->vertices[idx].y = y; frame->vertices[idx].z = z;
  frame->vertices[idx].normal_x = nx; frame->vertices[idx].normal_y = ny; frame->vertices[idx].normal_z = nz;
}

static void Poly(tgeo_polygon *poly, int a, int b, int c, int flat, int texinfo_word) {
  memset(poly, 0, sizeof(*poly));
  poly->a_idx = a*sizeof(svtx_vertex);
  poly->b_idx = b*sizeof(svtx_vertex);
  poly->c_idx = c*sizeof(svtx_vertex);
  poly->is_flat_shaded = flat;
  poly->texinfo_idx = texinfo_word;
}

/* a flat shaded, untextured triangle (texinfo 0: rgb 10, 20, 30) and a lit, textured one (texinfo 1, three words on:
   an 8-bit region of page 0x1234, segment 1, 2 across and 3 down, uv size 0, palette 5, 6), facing the light */
static void Model(void) {
  memset(frame_words, 0, sizeof(frame_words));
  memset(header_words, 0, sizeof(header_words));
  frame->length = PREVIEW_VERTICES;
  frame->x = 138; frame->y = 128; frame->z = 118;
  Vertex(0, 0, 0, 0, 0, 0, 127); Vertex(1, 10, 0, 0, 0, 0, 127);
  Vertex(2, 0, 20, 0, 0, 0, 127); Vertex(3, 30, 40, 50, 0, 0, 127);
  header->poly_count = 2;
  header->scale_x = header->scale_y = header->scale_z = 1;
  header->texinfo_count = 2;
  header->texinfos[0].type = 0;
  header->texinfos[0].r = 10; header->texinfos[0].g = 20; header->texinfos[0].b = 30;
  header->texinfos[1].type = 1;
  header->texinfos[1].r = 128; header->texinfos[1].g = 128; header->texinfos[1].b = 128;
  header->texinfos[1].tpage = 0x1234;
  header->texinfos[1].color_mode = 1;
  header->texinfos[1].segment = 1;
  header->texinfos[1].offs_x = 2;
  header->texinfos[1].offs_y = 3;
  header->texinfos[1].uv_idx = 0;
  header->texinfos[1].clut_x = 5;
  header->texinfos[1].clut_y = 6;
  header->texinfos[1].semi_trans = 1;
  Poly(&polys[0], 0, 1, 2, 1, 0);
  Poly(&polys[1], 1, 2, 3, 0, 3);
}

UTEST(preview, a_models_frame_is_a_triangle_for_each_polygon_where_its_vertices_are) {
  preview_tri tris[2];

  Model();
  ASSERT_EQ(2, PreviewTriangles(header, polys, frame, 0, tris, 2));
  ASSERT_EQ(10.0f, tris[0].pos[0][0]); /* the frame 10 across, its vertex at 0 */
  ASSERT_EQ(0.0f, tris[0].pos[0][1]);
  ASSERT_EQ(-10.0f, tris[0].pos[0][2]);
  ASSERT_EQ(40.0f, tris[1].pos[2][0]);
  ASSERT_EQ(40.0f, tris[1].pos[2][1]);
  ASSERT_EQ(40.0f, tris[1].pos[2][2]);
}

UTEST(preview, a_triangles_corners_are_scaled_axis_by_axis_by_its_models_scale) {
  preview_tri tris[2];

  Model();
  header->scale_x = 2; header->scale_y = 3; header->scale_z = 4;
  PreviewTriangles(header, polys, frame, 0, tris, 2);
  ASSERT_EQ(2*40.0f, tris[1].pos[2][0]);
  ASSERT_EQ(3*40.0f, tris[1].pos[2][1]);
  ASSERT_EQ(4*40.0f, tris[1].pos[2][2]);
}

UTEST(preview, a_flat_shaded_untextured_polygon_is_its_colour_all_over) {
  preview_tri tris[2];
  int k;

  Model();
  PreviewTriangles(header, polys, frame, 0, tris, 2);
  ASSERT_FALSE(tris[0].textured);
  for (k=0;k<3;k++) {
    ASSERT_EQ(10, tris[0].rgb[k][0]);
    ASSERT_EQ(20, tris[0].rgb[k][1]);
    ASSERT_EQ(30, tris[0].rgb[k][2]);
  }
}

UTEST(preview, a_lit_polygon_facing_the_light_is_its_full_colour) {
  preview_tri tris[2];

  Model();
  PreviewTriangles(header, polys, frame, 0, tris, 2);
  ASSERT_EQ(128, tris[1].rgb[0][0]);
}

UTEST(preview, a_lit_polygon_facing_away_from_the_light_is_its_ambient_share) {
  preview_tri tris[2];

  Model();
  frame->vertices[1].normal_z = -127;
  PreviewTriangles(header, polys, frame, 0, tris, 2);
  ASSERT_EQ(77, tris[1].rgb[0][0]); /* 128 * 0.6 */
}

UTEST(preview, a_textured_polygon_has_its_regions_corners_in_its_page_and_its_pages_key) {
  preview_tri tris[2];

  Model();
  PreviewTriangles(header, polys, frame, 0, tris, 2);
  ASSERT_TRUE(tris[1].textured);
  ASSERT_EQ(136.0f, tris[1].uv[0][0]); /* (32 * 1 + 2) * 4 pixels a 16-bit word, at 8 bits */
  ASSERT_EQ(12.0f, tris[1].uv[0][1]); /* 3 * 4 */
  ASSERT_EQ(139.0f, tris[1].uv[1][0]);
  ASSERT_EQ(15.0f, tris[1].uv[2][1]);
  ASSERT_EQ((eid_t)0x1234, tris[1].page.tpage);
  ASSERT_EQ(1, tris[1].page.color_mode);
  ASSERT_EQ(5, tris[1].page.clut_x);
  ASSERT_EQ(6, tris[1].page.clut_y);
  ASSERT_EQ(1, tris[1].page.semi_trans);
}

UTEST(preview, no_more_triangles_than_room_is_made_for) {
  preview_tri tris[1];

  Model();
  ASSERT_EQ(1, PreviewTriangles(header, polys, frame, 0, tris, 1));
}

/* a triangle 10 across and 20 up from 0, 0, 0 */
static void Fitted(preview_tri *tri) {
  memset(tri, 0, sizeof(*tri));
  tri->pos[1][0] = 10;
  tri->pos[2][1] = 20;
}

UTEST(preview, a_view_centres_the_models_middle_and_fits_its_bounds_diagonal_to_stay_in_view_as_it_turns) {
  preview_tri tri;
  preview_view view;
  float out[3];

  Fitted(&tri);
  view = PreviewFit(&tri, 1);
  PreviewViewPoint(&view, tri.pos[2], 0, 0, out);
  ASSERT_NEAR(-0.4025f, out[0], 0.001f); /* 5 left of the middle; a diagonal of 22.36 (10 by 20) fitted to 1.8 */
  ASSERT_NEAR(0.805f, out[1], 0.001f);
  ASSERT_NEAR(0.0f, out[2], 0.001f);
}

UTEST(preview, a_view_turns_the_model_about_its_middle_upright) {
  preview_tri tri;
  preview_view view;
  float out[3];

  Fitted(&tri);
  view = PreviewFit(&tri, 1);
  PreviewViewPoint(&view, tri.pos[1], 0x400, 0, out); /* a quarter turn */
  ASSERT_NEAR(0.0f, out[0], 0.001f);
  ASSERT_NEAR(-0.805f, out[1], 0.001f);
  ASSERT_NEAR(-0.4025f, out[2], 0.001f);
}

UTEST(preview, a_view_leans_the_model_down_to_show_its_top) {
  preview_tri tri;
  preview_view view;
  float out[3];

  Fitted(&tri);
  view = PreviewFit(&tri, 1);
  PreviewViewPoint(&view, tri.pos[2], 0, 0x400, out); /* leant a quarter turn: its top towards the viewer */
  ASSERT_NEAR(-0.4025f, out[0], 0.001f);
  ASSERT_NEAR(0.0f, out[1], 0.001f);
  ASSERT_NEAR(0.805f, out[2], 0.001f);
}

UTEST(preview, a_coloured_frames_corners_are_their_vertices_colours_tinted_by_their_polygons) {
  preview_tri tris[2];

  Model();
  header->texinfos[0].r = 64; header->texinfos[0].g = 64; header->texinfos[0].b = 64; /* half */
  frame->vertices[0].normal_x = (int8_t)200; /* a coloured frame's vertices have colours where normals would be */
  frame->vertices[0].normal_y = 100;
  frame->vertices[0].normal_z = 50;
  PreviewTriangles(header, polys, frame, 1, tris, 2);
  ASSERT_EQ(100, tris[0].rgb[0][0]);
  ASSERT_EQ(50, tris[0].rgb[0][1]);
  ASSERT_EQ(25, tris[0].rgb[0][2]);
}

UTEST(preview, a_tint_below_0_is_a_share_of_white) {
  preview_tri tris[2];

  Model();
  header->texinfos[0].t1 = -64;
  frame->vertices[0].normal_x = (int8_t)200;
  PreviewTriangles(header, polys, frame, 1, tris, 2);
  ASSERT_EQ(225, tris[0].rgb[0][0]); /* (64 of white's 255 and 63 of the colour's 200) / 128 */
}

/* a view of a model at 0, fitted to a scale of 1 */
static preview_view UnitView(void) {
  preview_view view;

  memset(&view, 0, sizeof(view));
  view.side = PREVIEW_FILL;
  return view;
}

UTEST(preview, a_quarter_turn_turns_a_point_in_front_to_the_right) {
  preview_view view;
  float pos[3] = { 0, 0, 1 }, out[3];

  view = UnitView();
  PreviewViewPoint(&view, pos, 0x400, 0, out);
  ASSERT_NEAR(1.0f, out[0], 0.001f);
  ASSERT_NEAR(0.0f, out[2], 0.001f);
}

UTEST(preview, a_lean_takes_a_point_in_front_down) {
  preview_view view;
  float pos[3] = { 0, 0, 1 }, out[3];

  view = UnitView();
  PreviewViewPoint(&view, pos, 0, 0x400, out);
  ASSERT_NEAR(-1.0f, out[1], 0.001f);
}

/* a sprite frame: a 16-bit region of page 0x5678, 1 across and 2 down, 4 pixels square (uv size 0) */
static texinfo2 Sprite(void) {
  texinfo2 info;

  memset(&info, 0, sizeof(info));
  info.r = 128; info.g = 128; info.b = 128;
  info.color_mode = 2;
  info.offs_x = 1;
  info.offs_y = 2;
  info.uv_idx = 0;
  return info;
}

UTEST(preview, a_sprites_frame_is_a_square_of_its_texture_its_middle_at_0_its_top_up) {
  preview_tri tris[2];
  texinfo2 info;

  info = Sprite();
  ASSERT_EQ(2, PreviewSprite(&info, 0x5678, tris));
  ASSERT_EQ(-1.5f, tris[0].pos[0][0]); /* the region's top left corner */
  ASSERT_EQ(1.5f, tris[0].pos[0][1]);
  ASSERT_EQ(1.5f, tris[0].pos[1][0]); /* its top right */
  ASSERT_EQ(-1.5f, tris[0].pos[2][1]); /* its bottom left */
  ASSERT_EQ(1.5f, tris[1].pos[1][0]); /* the other half's bottom right */
  ASSERT_EQ(-1.5f, tris[1].pos[1][1]);
}

UTEST(preview, a_sprites_square_has_its_regions_corners_in_its_page) {
  preview_tri tris[2];
  texinfo2 info;

  info = Sprite();
  PreviewSprite(&info, 0x5678, tris);
  ASSERT_TRUE(tris[0].textured);
  ASSERT_EQ(2.0f, tris[0].uv[0][0]); /* 1 word across, 2 pixels a word at 16 bits */
  ASSERT_EQ(8.0f, tris[0].uv[0][1]); /* 2 * 4 */
  ASSERT_EQ(5.0f, tris[1].uv[1][0]);
  ASSERT_EQ(11.0f, tris[1].uv[1][1]);
  ASSERT_EQ((eid_t)0x5678, tris[1].page.tpage);
  ASSERT_EQ(2, tris[1].page.color_mode);
  ASSERT_EQ(128, tris[1].rgb[2][0]);
}

UTEST(preview, a_sprites_square_has_its_palette) {
  preview_tri tris[2];
  texinfo2 info;

  info = Sprite();
  info.clut_x = 3;
  info.clut_y = 4;
  PreviewSprite(&info, 0x5678, tris);
  ASSERT_EQ(3, tris[0].page.clut_x);
  ASSERT_EQ(4, tris[0].page.clut_y);
}
