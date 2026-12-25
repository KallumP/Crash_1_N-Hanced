#include <string.h>
#include "utest.h"
#include "pc/sequel_model.h"

#define INFO_SIZE 0x50
#define POLYS_MAX 16
#define END 0xFFFFFFFFu
#define KEY_NONE 0x57

/* a model entry as a level's pages hold it: its items' offsets from its start, then its items */
static struct {
  uint8_t head[sizeof(entry) + 7*sizeof(uint32_t)];
  uint8_t info[INFO_SIZE];
  uint32_t polys[POLYS_MAX];
  uint8_t colours[4*4];
  uint8_t textures[3*SEQUEL_TEXTURE_SIZE];
  int32_t animated[2];
  uint32_t positions[3];
} m;

static void Put32(uint8_t *at, uint32_t value) {
  memcpy(at, &value, 4);
}

static uint32_t OffsetOf(const void *at) {
  return (uint32_t)((const uint8_t*)at - m.head);
}

static entry *Model(int poly_count, int item_count) {
  entry *en;

  memset(&m, 0, sizeof(m));
  en = (entry*)m.head;
  en->magic = MAGIC_ENTRY;
  en->type = SEQUEL_MODEL_TYPE;
  en->item_count = item_count;
  en->item_offsets[0] = OffsetOf(m.info);
  en->item_offsets[1] = OffsetOf(m.polys);
  en->item_offsets[2] = OffsetOf(&m.polys[poly_count]);
  Put32(m.info + 0x2C, poly_count);
  return en;
}

/* its counts, and its other items laid out end to end after its triangles */
static entry *Laid(entry *en, int colours, int textures, int animated, int positions) {
  Put32(m.info + 0x3C, colours);
  Put32(m.info + 0x34, textures);
  Put32(m.info + 0x48, animated);
  Put32(m.info + 0x38, positions + 2);
  Put32(m.info + 0x4C, 2);
  en->item_offsets[3] = en->item_offsets[2] + 4*colours;
  en->item_offsets[4] = en->item_offsets[3] + SEQUEL_TEXTURE_SIZE*textures;
  en->item_offsets[5] = en->item_offsets[4] + 4*animated;
  en->item_offsets[6] = en->item_offsets[5] + 4*positions;
  return en;
}

static int Read(entry *en, sequel_model *model) {
  return SequelReadModel(en, sizeof(m), model);
}

UTEST(sequel_model, a_model_whose_items_run_past_its_room_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 1000, 0, 0, 0); /* its colours' item 4000 bytes long, past the end of m */
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_of_five_items_is_read_uncompressed) {
  sequel_model model;

  ASSERT_EQ(1, Read(Laid(Model(1, 5), 0, 0, 0, 0), &model));
  ASSERT_TRUE(model.positions == 0);
}

UTEST(sequel_model, a_model_of_six_items_is_read_with_its_frames_compression) {
  sequel_model model;

  ASSERT_EQ(1, Read(Laid(Model(1, 6), 0, 0, 0, 3), &model));
  ASSERT_EQ(3, model.position_count);
  ASSERT_EQ(3, model.vertex_count);
  ASSERT_EQ(2, model.special_count);
}

UTEST(sequel_model, a_models_scale_and_texture_pages_are_in_its_first_item) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info, 3000); Put32(m.info + 4, 3100); Put32(m.info + 8, 3200);
  Put32(m.info + 0x40, 2);
  Put32(m.info + 0xC, NSStringToEID((char*)"Si1aT"));
  Put32(m.info + 0x10, NSStringToEID((char*)"Si1bT"));
  Read(en, &model);
  ASSERT_EQ(3000, model.scale[0]);
  ASSERT_EQ(3100, model.scale[1]);
  ASSERT_EQ(3200, model.scale[2]);
  ASSERT_EQ(2, model.page_count);
  ASSERT_EQ(NSStringToEID((char*)"Si1bT"), model.pages[1]);
}

UTEST(sequel_model, a_model_of_too_many_texture_pages_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info + 0x40, SEQUEL_MODEL_PAGES_MAX + 1);
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_of_as_many_texture_pages_as_are_held_is_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info + 0x40, SEQUEL_MODEL_PAGES_MAX);
  ASSERT_EQ(1, Read(en, &model));
}

UTEST(sequel_model, a_model_of_a_negative_texture_page_count_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  Put32(m.info + 0x40, (uint32_t)-1);
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_of_another_item_count_isnt_read) {
  sequel_model model;

  ASSERT_EQ(0, Read(Laid(Model(1, 4), 0, 0, 0, 0), &model));
}

UTEST(sequel_model, a_model_whose_counts_dont_fit_its_items_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 2, 0, 0, 0);
  Put32(m.info + 0x3C, 3);
  ASSERT_EQ(0, Read(en, &model));
}

UTEST(sequel_model, a_model_whose_first_item_is_short_isnt_read) {
  sequel_model model;
  entry *en;

  en = Laid(Model(1, 5), 0, 0, 0, 0);
  en->item_offsets[1] = en->item_offsets[0] + INFO_SIZE - 4;
  ASSERT_EQ(0, Read(en, &model));
}

/* a triangle item: its strip type and subtype, colour, texture, and vertex key */
static uint32_t Tri(int type, int subtype, int colour, int texture, int key) {
  return (uint32_t)texture | (colour << 9) | (key << 16) | ((uint32_t)((type << 2) | subtype) << 28);
}

/* one that reuses the vertex key last named */
static uint32_t Again(uint32_t tri) {
  return tri | (1u << 26);
}

static uint32_t Animated(uint32_t tri) {
  return tri | (1u << 8);
}

static uint32_t Colours(int first, int second) {
  return (first << 2) | (second << 9);
}

static sequel_model Strips(const uint32_t *polys, int count) {
  sequel_model model;

  memset(&model, 0, sizeof(model));
  model.polys = polys;
  model.poly_count = count;
  model.texture_count = 3;
  model.textures = m.textures;
  model.animated = m.animated;
  model.animated_count = 2;
  return model;
}

static int Triangles(const uint32_t *polys, int count, sequel_triangle *tris) {
  sequel_model model = Strips(polys, count);

  return SequelTriangles(&model, tris, 8);
}

UTEST(sequel_model, three_type_2_items_are_a_triangle_of_their_own_three_vertices) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  ASSERT_EQ(1, Triangles(polys, 4, tris));
  ASSERT_EQ(0, tris[0].vertices[0]);
  ASSERT_EQ(1, tris[0].vertices[1]);
  ASSERT_EQ(2, tris[0].vertices[2]);
  ASSERT_EQ(1, tris[0].colours[0]);
  ASSERT_EQ(2, tris[0].colours[1]);
  ASSERT_EQ(3, tris[0].colours[2]);
}

UTEST(sequel_model, six_type_2_items_are_two_triangles) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2),
    Tri(2, 0, 4, 0, 3), Tri(2, 0, 5, 0, 4), Tri(2, 0, 6, 0, 5), END };
  sequel_triangle tris[8];

  ASSERT_EQ(2, Triangles(polys, 7, tris));
  ASSERT_EQ(3, tris[1].vertices[0]);
  ASSERT_EQ(6, tris[1].colours[2]);
}

UTEST(sequel_model, a_type_0_item_joins_its_vertex_to_the_two_before_it) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(0, 0, 4, 0, 3), END };
  sequel_triangle tris[8];

  ASSERT_EQ(2, Triangles(polys, 5, tris));
  ASSERT_EQ(3, tris[1].vertices[0]);
  ASSERT_EQ(2, tris[1].vertices[1]);
  ASSERT_EQ(1, tris[1].vertices[2]);
  ASSERT_EQ(4, tris[1].colours[0]);
  ASSERT_EQ(3, tris[1].colours[1]);
  ASSERT_EQ(2, tris[1].colours[2]);
}

UTEST(sequel_model, a_colour_item_gives_the_colours_of_the_two_corners_after_the_first) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Colours(8, 9),
    Tri(0, 0, 4, 0, 3), END };
  sequel_triangle tris[8];

  ASSERT_EQ(2, Triangles(polys, 6, tris));
  ASSERT_EQ(3, tris[1].vertices[0]);
  ASSERT_EQ(4, tris[1].colours[0]);
  ASSERT_EQ(8, tris[1].colours[1]);
  ASSERT_EQ(9, tris[1].colours[2]);
}

UTEST(sequel_model, a_type_1_item_joins_its_vertex_and_the_one_before_to_its_strips_start) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(0, 0, 4, 0, 3),
    Tri(1, 0, 5, 0, 4), END };
  sequel_triangle tris[8];

  ASSERT_EQ(3, Triangles(polys, 6, tris));
  ASSERT_EQ(4, tris[2].vertices[0]);
  ASSERT_EQ(3, tris[2].vertices[1]);
  ASSERT_EQ(1, tris[2].vertices[2]);
  ASSERT_EQ(5, tris[2].colours[0]);
  ASSERT_EQ(4, tris[2].colours[1]);
  ASSERT_EQ(2, tris[2].colours[2]);
}

UTEST(sequel_model, an_item_naming_a_key_again_reuses_the_vertex_it_last_named) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 5), Tri(2, 0, 2, 0, 6), Tri(2, 0, 3, 0, 7), Again(Tri(0, 0, 4, 0, 5)), END };
  sequel_triangle tris[8];

  ASSERT_EQ(2, Triangles(polys, 5, tris));
  ASSERT_EQ(0, tris[1].vertices[0]);
  ASSERT_EQ(2, tris[1].vertices[1]);
}

UTEST(sequel_model, an_item_naming_again_a_key_never_named_is_a_broken_model) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, KEY_NONE), Tri(2, 0, 2, 0, 6), Tri(2, 0, 3, 0, 7),
    Again(Tri(0, 0, 4, 0, KEY_NONE)), END };
  sequel_triangle tris[8];

  ASSERT_EQ(-1, Triangles(polys, 5, tris));
}

UTEST(sequel_model, a_strip_joining_vertices_before_the_first_is_a_broken_model) {
  uint32_t polys[] = { Tri(0, 0, 1, 0, 1), END };
  sequel_triangle tris[8];

  ASSERT_EQ(-1, Triangles(polys, 2, tris));
}

UTEST(sequel_model, a_type_1_item_after_singles_joins_to_the_last_single) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(1, 0, 4, 0, 3), END };
  sequel_triangle tris[8];

  ASSERT_EQ(2, Triangles(polys, 5, tris));
  ASSERT_EQ(2, tris[1].vertices[2]);
}

UTEST(sequel_model, a_type_1_items_third_colour_is_its_strips_start_item_two_before_its_last_strip_item) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(0, 0, 4, 0, 3),
    Tri(1, 0, 5, 0, 4), END };
  sequel_triangle tris[8];

  Triangles(polys, 6, tris);
  ASSERT_EQ(2, tris[2].colours[2]);
}

UTEST(sequel_model, a_type_1_items_third_colour_is_a_colour_items_second_after_its_strips_start) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Colours(8, 9),
    Tri(0, 0, 4, 0, 3), Tri(1, 0, 5, 0, 4), END };
  sequel_triangle tris[8];

  ASSERT_EQ(3, Triangles(polys, 7, tris));
  ASSERT_EQ(9, tris[2].colours[2]);
}

UTEST(sequel_model, a_type_1_items_third_colour_is_a_colour_items_first_at_its_strips_start) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Colours(8, 9),
    Tri(0, 0, 4, 0, 3), Tri(0, 0, 5, 0, 4), Tri(1, 0, 6, 0, 5), END };
  sequel_triangle tris[8];

  ASSERT_EQ(4, Triangles(polys, 8, tris));
  ASSERT_EQ(8, tris[3].colours[2]);
}

UTEST(sequel_model, a_colour_item_two_before_gives_the_colour_of_the_third_corner) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Colours(8, 9),
    Tri(0, 0, 4, 0, 3), Tri(0, 0, 5, 0, 4), END };
  sequel_triangle tris[8];

  ASSERT_EQ(3, Triangles(polys, 7, tris));
  ASSERT_EQ(4, tris[2].colours[1]);
  ASSERT_EQ(8, tris[2].colours[2]);
}

UTEST(sequel_model, a_single_with_too_few_items_after_it_to_be_a_triangle_isnt_one) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(2, 0, 4, 0, 3), END };
  sequel_triangle tris[8];

  ASSERT_EQ(1, Triangles(polys, 5, tris));
}

UTEST(sequel_model, a_triangle_of_singles_past_the_last_vertex_is_a_broken_model) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(2, 0, 4, 0, 3),
    Tri(2, 0, 5, 0, 4), END };
  sequel_triangle tris[8];

  ASSERT_EQ(-1, Triangles(polys, 6, tris));
}

UTEST(sequel_model, the_end_item_ends_the_triangles) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END,
    Tri(2, 0, 4, 0, 3), Tri(2, 0, 5, 0, 4), Tri(2, 0, 6, 0, 5) };
  sequel_triangle tris[8];

  ASSERT_EQ(1, Triangles(polys, 7, tris));
}

UTEST(sequel_model, no_more_triangles_are_given_than_asked_for) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(0, 0, 4, 0, 3), END };
  sequel_triangle tris[8];
  sequel_model model = Strips(polys, 5);

  ASSERT_EQ(1, SequelTriangles(&model, tris, 1));
}

UTEST(sequel_model, a_subtype_0_triangle_is_two_sided) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_TRUE(tris[0].two_sided);
}

UTEST(sequel_model, a_subtype_2_triangle_is_two_sided) {
  uint32_t polys[] = { Tri(2, 2, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_TRUE(tris[0].two_sided);
}

UTEST(sequel_model, a_subtype_3_triangle_is_one_sided) {
  uint32_t polys[] = { Tri(2, 3, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_FALSE(tris[0].two_sided);
}

UTEST(sequel_model, a_subtype_1_triangle_is_one_sided) {
  uint32_t polys[] = { Tri(2, 1, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_FALSE(tris[0].two_sided);
}

UTEST(sequel_model, a_one_sided_type_2_triangle_is_drawn_back_to_front_its_texture_too) {
  uint32_t polys[] = { Tri(2, 1, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_EQ(2, tris[0].vertices[0]);
  ASSERT_EQ(0, tris[0].vertices[2]);
  ASSERT_EQ(3, tris[0].colours[0]);
  ASSERT_EQ(2, tris[0].uv_points[0]);
  ASSERT_EQ(1, tris[0].uv_points[1]);
  ASSERT_EQ(0, tris[0].uv_points[2]);
}

UTEST(sequel_model, a_type_2_subtype_3_triangle_is_drawn_as_it_is) {
  uint32_t polys[] = { Tri(2, 3, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_EQ(0, tris[0].vertices[0]);
  ASSERT_EQ(0, tris[0].uv_points[0]);
  ASSERT_EQ(2, tris[0].uv_points[2]);
}

UTEST(sequel_model, a_type_0_subtype_3_triangle_is_drawn_back_to_front_its_texture_as_it_is) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(0, 3, 4, 0, 3), END };
  sequel_triangle tris[8];

  Triangles(polys, 5, tris);
  ASSERT_EQ(1, tris[1].vertices[0]);
  ASSERT_EQ(3, tris[1].vertices[2]);
  ASSERT_EQ(0, tris[1].uv_points[0]);
  ASSERT_EQ(2, tris[1].uv_points[2]);
}

UTEST(sequel_model, a_two_sided_type_0_triangle_takes_its_texture_back_to_front) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), Tri(0, 0, 4, 0, 3), END };
  sequel_triangle tris[8];

  Triangles(polys, 5, tris);
  ASSERT_EQ(3, tris[1].vertices[0]);
  ASSERT_EQ(2, tris[1].uv_points[0]);
  ASSERT_EQ(0, tris[1].uv_points[2]);
}

UTEST(sequel_model, a_triangle_of_texture_0_is_untextured) {
  uint32_t polys[] = { Tri(2, 0, 1, 0, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_EQ(SEQUEL_NO_TEXTURE, tris[0].texture);
}

UTEST(sequel_model, a_triangles_texture_counts_from_1) {
  uint32_t polys[] = { Tri(2, 0, 1, 2, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  Triangles(polys, 4, tris);
  ASSERT_EQ(1, tris[0].texture);
}

UTEST(sequel_model, an_animated_triangle_takes_the_texture_its_animated_entry_names_counting_from_1) {
  uint32_t polys[] = { Animated(Tri(2, 0, 1, 1, 0)), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  memset(&m, 0, sizeof(m));
  m.animated[1] = 3;
  ASSERT_EQ(1, Triangles(polys, 4, tris));
  ASSERT_EQ(2, tris[0].texture);
}

UTEST(sequel_model, an_animated_triangle_by_distance_takes_its_nearest_texture) {
  uint32_t polys[] = { Animated(Tri(2, 0, 1, 0, 0)), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  memset(&m, 0, sizeof(m));
  m.animated[0] = (int32_t)(0x80000000u | (1u << 29) | 1);
  ASSERT_EQ(1, Triangles(polys, 4, tris));
  ASSERT_EQ(1, tris[0].texture);
}

UTEST(sequel_model, an_animated_triangle_over_time_takes_its_first_frames_texture) {
  uint32_t polys[] = { Animated(Tri(2, 0, 1, 0, 0)), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  memset(&m, 0, sizeof(m));
  m.animated[0] = (6 << 19) | (3 << 12) | 1;
  ASSERT_EQ(1, Triangles(polys, 4, tris));
  ASSERT_EQ(2, tris[0].texture);
}

UTEST(sequel_model, an_animated_triangle_whose_entry_isnt_in_the_list_isnt_drawn) {
  uint32_t polys[] = { Animated(Tri(2, 0, 1, 2, 0)), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  memset(&m, 0, sizeof(m));
  ASSERT_EQ(0, Triangles(polys, 4, tris));
}

UTEST(sequel_model, an_animated_triangle_whose_texture_isnt_in_the_list_isnt_drawn) {
  uint32_t polys[] = { Animated(Tri(2, 0, 1, 0, 0)), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  memset(&m, 0, sizeof(m));
  m.animated[0] = (int32_t)(0x80000000u | (1u << 29) | 3);
  ASSERT_EQ(0, Triangles(polys, 4, tris));
}

UTEST(sequel_model, an_animated_entry_of_no_texture_is_untextured) {
  uint32_t polys[] = { Animated(Tri(2, 0, 1, 0, 0)), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  memset(&m, 0, sizeof(m));
  ASSERT_EQ(1, Triangles(polys, 4, tris));
  ASSERT_EQ(SEQUEL_NO_TEXTURE, tris[0].texture);
}

UTEST(sequel_model, a_triangle_whose_texture_isnt_in_the_list_isnt_drawn) {
  uint32_t polys[] = { Tri(2, 0, 1, 4, 0), Tri(2, 0, 2, 0, 1), Tri(2, 0, 3, 0, 2), END };
  sequel_triangle tris[8];

  ASSERT_EQ(0, Triangles(polys, 4, tris));
}
