#include <string.h>
#include <stdlib.h>
#include "utest.h"
#include "pc/sequel_convert.h"
#include "pc/sequel_level.h"
#include "pc/sequel_parts.h"
#include "pc/sequel_names.h"
#include "pc/sequel_resample.h"
#include "pc/standin_model.h"
#include "pc/standin.h"
#include "pc/borrow.h"
#include "formats/tgeo.h"
#include "formats/cvtx.h"
#include "pc/gfx/uvmap.h"

#define PAGES      5
#define INFO_SIZE  0x50
#define END        0xFFFFFFFFu
#define VERTICES   3
#define COLOURS    10
#define LONG_FRAMES 500

static uint8_t pages[PAGES * PAGE_SIZE];
static size_t page_used[PAGES];
static int game;

static eid_t Name(const char *name) { return NSStringToEID((char*)name); }
static void Put16(uint8_t *at, uint16_t value) { memcpy(at, &value, 2); }
static void Put32(uint8_t *at, uint32_t value) { memcpy(at, &value, 4); }

static uint8_t *Item(entry *en, int idx) { return (uint8_t*)en + en->item_offsets[idx]; }

/* an entry at the end of page idx, its items as long as sizes gives */
static entry *Entry(int idx, eid_t eid, int type, const size_t *sizes, int count) {
  page *pg;
  entry *en;
  size_t at;
  int i;

  pg = (page*)&pages[idx * PAGE_SIZE];
  at = page_used[idx];
  pg->entry_offsets[pg->entry_count++] = at;
  en = (entry*)&pages[idx * PAGE_SIZE + at];
  en->magic = MAGIC_ENTRY;
  en->eid = eid;
  en->type = type;
  en->item_count = count;
  en->item_offsets[0] = sizeof(entry) + (count + 1) * sizeof(uint32_t);
  for (i=0;i<count;i++)
    en->item_offsets[i + 1] = en->item_offsets[i] + (sizes[i] + 3) / 4 * 4;
  page_used[idx] = at + en->item_offsets[count];
  return en;
}

/* a triangle item, as test_sequel_model makes them; Again's names its vertex key again */
static uint32_t Tri(int colour, int texture, int key) {
  return (uint32_t)texture | (colour << 9) | (key << 16) | (8u << 28);
}

static uint32_t Again(uint32_t tri) { return tri | (1u << 26); }

/* two triangles of vertices 0, 1 and 2 and its first texture: the second's vertex 0 of colour 9, not 1 */
static void Model(eid_t name) {
  const uint32_t polys[] = { Tri(1, 1, 0), Tri(2, 1, 1), Tri(3, 1, 2),
    Again(Tri(9, 1, 0)), Again(Tri(2, 1, 1)), Again(Tri(3, 1, 2)), END };
  const uint8_t texture[SEQUEL_TEXTURE_SIZE] = { 16, 32, 0, 0, 47, 32, 0, 0, 16, 63 };
  const size_t sizes[] = { INFO_SIZE, sizeof(polys), 4*COLOURS, SEQUEL_TEXTURE_SIZE, 0 };
  uint8_t *info, *colours;
  entry *en;
  int i;

  en = Entry(1, name, SEQUEL_MODEL_TYPE, sizes, 5);
  info = Item(en, 0);
  Put32(info, 3000); Put32(info + 4, 3100); Put32(info + 8, 3200);
  Put32(info + 0xC, Name("Si1aT")); Put32(info + 0x40, 1);
  Put32(info + 0x2C, 7); Put32(info + 0x34, 1); Put32(info + 0x38, VERTICES); Put32(info + 0x3C, COLOURS);
  memcpy(Item(en, 1), polys, sizeof(polys));
  colours = Item(en, 2);
  for (i=0;i<COLOURS;i++) {
    colours[i*4] = i*10; colours[i*4 + 1] = i*10 + 1; colours[i*4 + 2] = i*10 + 2;
  }
  memcpy(Item(en, 3), texture, sizeof(texture));
}

static size_t HeaderSize(void) { return game == STANDIN_CRASH_3 ? 28 : 24; }

/* a frame of its model's 3 vertices, each axis of vertex v at its place in the frame and the step after it */
static void Frame(uint8_t *at, eid_t model, int16_t x, int step) {
  int v;

  Put16(at, x); Put16(at + 2, 80); Put16(at + 4, -120);
  if (game == STANDIN_CRASH_3) {
    Put32(at + 16, VERTICES); Put32(at + 24, 28);
  } else {
    Put32(at + 8, VERTICES); Put32(at + 16, model); Put32(at + 20, 24);
  }
  for (v=0;v<VERTICES*3;v++)
    at[HeaderSize() + v] = (v + 1) * 10 + step;
}

/* an animation of frames of its own, each step 2 on from the one before, its place 8 further across */
static void Anim(int idx, eid_t name, eid_t model, int frames) {
  size_t sizes[LONG_FRAMES];
  entry *en;
  int i;

  for (i=0;i<frames;i++)
    sizes[i] = HeaderSize() + VERTICES*3;
  en = Entry(idx, name, SEQUEL_ANIM_TYPE, sizes, frames);
  for (i=0;i<frames;i++)
    Frame(Item(en, i), model, 40 + 8*i, 2*i);
}

static uint8_t *group_at;

static void Group(eid_t anim, eid_t model, int frames, int interpolated) {
  if (game == STANDIN_CRASH_3) {
    Put16(group_at, 1); Put16(group_at + 2, frames); Put32(group_at + 4, interpolated);
    Put32(group_at + 12, model); Put32(group_at + 16, anim);
    group_at += 20;
  } else {
    Put16(group_at, 1); Put16(group_at + 2, frames); Put32(group_at + 4, anim); Put32(group_at + 8, interpolated);
    group_at += 12;
  }
}

static void TexturePage(void) {
  tpage *tp;

  tp = (tpage*)&pages[3 * PAGE_SIZE];
  tp->magic = MAGIC_PAGE;
  tp->type = TEXTURE_PAGE_TYPE;
  tp->eid = Name("Si1aT");
  tp->data[PAGE_SIZE - 1] = 0x5A;
}

/*
 * its model, Si1aG; Si1aV, 2 frames shown as 3; Si2aV, 1 frame; Xx1aV, of another model; and Si1aG's texture page.
 * Lo1aV, LONG_FRAMES frames shown as twice as many, with more
 */
static void Level(int of_game, int with_long) {
  const size_t object_sizes[] = { 0, 0, 0, 0, 0, 80 };
  int i;

  game = of_game;
  memset(pages, 0, sizeof(pages));
  for (i=0;i<PAGES;i++) {
    ((page*)&pages[i * PAGE_SIZE])->magic = MAGIC_PAGE;
    page_used[i] = 0x100;
  }
  group_at = Item(Entry(0, Name("CocoC"), SEQUEL_OBJECT_TYPE, object_sizes, 6), SEQUEL_FRAME_GROUPS_ITEM);
  Model(Name("Si1aG"));
  Model(Name("Xx1aG"));
  Anim(2, Name("Si1aV"), Name("Si1aG"), 2);
  Anim(2, Name("Si2aV"), Name("Si1aG"), 1);
  Anim(2, Name("Xx1aV"), Name("Xx1aG"), 1);
  Group(Name("Si1aV"), Name("Si1aG"), 3, 1);
  Group(Name("Si2aV"), Name("Si1aG"), 1, 0);
  Group(Name("Xx1aV"), Name("Xx1aG"), 1, 0);
  TexturePage();
  if (!with_long) { return; }
  Anim(4, Name("Lo1aV"), Name("Si1aG"), LONG_FRAMES);
  Group(Name("Lo1aV"), Name("Si1aG"), 2*LONG_FRAMES - 1, 1);
}

static uint8_t *converted;
static size_t converted_size;

static uint8_t *Convert(const char *anim) {
  free(converted);
  converted = SequelConvertLevel(pages, sizeof(pages), game, Name(anim), &converted_size);
  return converted;
}

static entry *Converted(const char *name) {
  return converted ? BorrowFindEntry(converted, converted_size, Name(name)) : 0;
}

static uint32_t nothing[64]; /* what's read of an entry the level hasn't */

static uint8_t *ItemOf(const char *name, int idx) {
  entry *en;

  en = Converted(name);
  return en && idx < en->item_count ? Item(en, idx) : (uint8_t*)memset(nothing, 0, sizeof(nothing));
}

static const char *ModelName(void) { return game == STANDIN_CRASH_3 ? "Si1a3" : "Si1a2"; }
static tgeo_header *Header(void) { return (tgeo_header*)ItemOf(ModelName(), 0); }
static tgeo_polygon *Polygons(void) { return (tgeo_polygon*)ItemOf(ModelName(), 1); }
static cvtx_frame *FrameOf(const char *anim, int idx) { return (cvtx_frame*)ItemOf(anim, idx); }

UTEST(sequel_convert_level, a_converted_level_holds_its_animations_model_named_for_its_game) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_TRUE(Converted("Si1a2") != 0);
}

UTEST(sequel_convert_level, a_converted_model_is_of_crash_1s_model_type) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(TGEO_ENTRY_TYPE, Converted("Si1a2") ? Converted("Si1a2")->type : 0);
}

UTEST(sequel_convert_level, a_converted_models_polygons_are_its_triangles) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(2u, Header()->poly_count);
}

UTEST(sequel_convert_level, a_converted_models_scale_is_its_own) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(3000, Header()->scale_x);
  ASSERT_EQ(3100, Header()->scale_y);
  ASSERT_EQ(3200, Header()->scale_z);
}

UTEST(sequel_convert_level, a_converted_crash_3_models_scale_is_8_times_its_own) {
  Level(STANDIN_CRASH_3, 0);
  Convert("Si1aV");
  ASSERT_EQ(8*3000, Header()->scale_x);
}

/* crash 1's polygons wind the other way round from crash 2 and 3's, as their up and depth swap */
UTEST(sequel_convert_level, a_polygons_corners_are_its_vertices_6_bytes_each_wound_the_other_way) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(0, Polygons()[0].a_idx);
  ASSERT_EQ(12, Polygons()[0].b_idx);
  ASSERT_EQ(6, Polygons()[0].c_idx);
}

UTEST(sequel_convert_level, a_polygons_texture_corners_are_wound_the_other_way_with_it) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(31, uv_map[Header()->texinfos[0].uv_idx][1].y);
  ASSERT_EQ(31, uv_map[Header()->texinfos[0].uv_idx][2].x);
}

UTEST(sequel_convert_level, a_vertex_of_one_colour_is_one_vertex_its_triangles_share) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(6, Polygons()[1].c_idx);
}

UTEST(sequel_convert_level, a_vertex_of_two_colours_is_a_vertex_for_each) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(18, Polygons()[1].a_idx);
}

UTEST(sequel_convert_level, triangles_drawn_alike_share_their_texture_info) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(sizeof(texinfo) / sizeof(uint32_t), Header()->texinfo_count); /* the words they take */
  ASSERT_EQ(0, Polygons()[1].texinfo_idx);
}

UTEST(sequel_convert_level, a_models_texture_info_names_its_page_renamed) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(1, Header()->texinfos[0].type);
  ASSERT_EQ(SequelPageName(Name("Si1aT"), STANDIN_CRASH_2), Header()->texinfos[0].tpage);
}

UTEST(sequel_convert_level, a_models_texture_page_is_in_the_level_renamed) {
  tpage *tp;

  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  tp = converted ? BorrowFindTexturePage(converted, converted_size, SequelPageName(Name("Si1aT"), STANDIN_CRASH_2)) : 0;
  ASSERT_EQ(0x5A, tp ? tp->data[PAGE_SIZE - 1] : 0);
}

UTEST(sequel_convert_level, a_models_texture_page_isnt_in_the_level_by_its_own_name) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_TRUE(converted != 0);
  ASSERT_TRUE(BorrowFindTexturePage(converted, converted_size, Name("Si1aT")) == 0);
}

UTEST(sequel_convert_level, a_model_renamed_for_its_game_ends_in_its_number) {
  ASSERT_EQ(Name("Si1a3"), SequelModelName(Name("Si1aG"), STANDIN_CRASH_3));
}

UTEST(sequel_convert_level, a_page_renamed_for_its_game_isnt_named_as_a_model_is) {
  ASSERT_NE(SequelModelName(Name("Si1aT"), STANDIN_CRASH_3), SequelPageName(Name("Si1aT"), STANDIN_CRASH_3));
}

UTEST(sequel_convert_level, each_games_page_of_a_name_has_its_own) {
  ASSERT_NE(SequelPageName(Name("Si1aT"), STANDIN_CRASH_2), SequelPageName(Name("Si1aT"), STANDIN_CRASH_3));
}

UTEST(sequel_convert_level, a_converted_animation_is_coloured) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(STANDIN_COLOURED_ANIM_TYPE, Converted("Si1aV") ? Converted("Si1aV")->type : 0);
}

UTEST(sequel_convert_level, a_converted_frame_is_drawn_with_its_model) {
  Level(STANDIN_CRASH_3, 0);
  Convert("Si1aV");
  ASSERT_EQ(Name("Si1a3"), FrameOf("Si1aV", 0)->tgeo);
}

UTEST(sequel_convert_level, a_converted_frames_length_is_its_vertex_count) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(4u, FrameOf("Si1aV", 0)->length);
}

UTEST(sequel_convert_level, a_converted_vertex_is_its_own_across_then_up) {
  cvtx_vertex *v;

  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  v = &FrameOf("Si1aV", 0)->vertices[1];
  ASSERT_EQ(40, v->x);
  ASSERT_EQ(60, v->y);
}

UTEST(sequel_convert_level, a_converted_vertexs_depth_is_its_own) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(50, FrameOf("Si1aV", 0)->vertices[1].z);
}

UTEST(sequel_convert_level, a_converted_vertex_has_its_corners_colour) {
  cvtx_vertex *v;

  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  v = &FrameOf("Si1aV", 0)->vertices[3];
  ASSERT_EQ(10, v->x);
  ASSERT_EQ(90, v->r);
  ASSERT_EQ(91, v->g);
  ASSERT_EQ(92, v->b);
}

UTEST(sequel_convert_level, a_converted_frames_height_is_a_quarter_of_its_own_about_128) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(128 + 80/4, FrameOf("Si1aV", 0)->y);
}

/* its vertices 20 to 80 across, at a quarter of its own place about 128 */
UTEST(sequel_convert_level, an_animations_first_frame_is_moved_to_be_centred_across) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(128 + 40/4 - 50, FrameOf("Si1aV", 0)->x);
}

/* its vertices -10 to 50 in depth */
UTEST(sequel_convert_level, an_animations_first_frame_is_moved_to_be_centred_in_depth) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(128 - 120/4 - 20, FrameOf("Si1aV", 0)->z);
}

UTEST(sequel_convert_level, a_converted_crash_3_frames_place_is_a_32nd_of_its_own_about_128) {
  Level(STANDIN_CRASH_3, 0);
  Convert("Si1aV");
  ASSERT_EQ(128 + 80/32, FrameOf("Si1aV", 0)->y);
}

#define KEYED       255 /* vertices of a key each: all but the key that names none */
#define KEY_NONE    0x57
#define CORNERS_FIT (UINT16_MAX / sizeof(cvtx_vertex) + 1)

/* Ma1aG of items triangle items, a multiple of 3: KEYED vertices, then each named again, in turn, in one more colour
   if recoloured, or the same; and Ma1aV, its 1 frame */
static int KeyOf(int vertex) { return vertex < KEY_NONE ? vertex : vertex + 1; }

static void ManyItemsModel(int items, int recoloured) {
  static uint32_t polys[3 * KEYED * 17];
  const int colours = recoloured ? items / KEYED + 1 : 1;
  const size_t sizes[] = { INFO_SIZE, (items + 1) * sizeof(uint32_t), 4 * (size_t)colours, SEQUEL_TEXTURE_SIZE, 0 };
  const uint8_t texture[SEQUEL_TEXTURE_SIZE] = { 16, 32, 0, 0, 47, 32, 0, 0, 16, 63 };
  const size_t frame_size[] = { 24 + 3 * KEYED };
  uint8_t *info, *frame;
  entry *en;
  int i;

  for (i=0;i<items;i++)
    polys[i] = i < KEYED ? Tri(0, 1, KeyOf(i)) : Again(Tri(recoloured ? i / KEYED : 0, 1, KeyOf(i % KEYED)));
  polys[items] = END;
  en = Entry(4, Name("Ma1aG"), SEQUEL_MODEL_TYPE, sizes, 5);
  info = Item(en, 0);
  Put32(info, 3000); Put32(info + 4, 3100); Put32(info + 8, 3200);
  Put32(info + 0xC, Name("Si1aT")); Put32(info + 0x40, 1);
  Put32(info + 0x2C, items + 1); Put32(info + 0x34, 1); Put32(info + 0x38, KEYED);
  Put32(info + 0x3C, colours);
  memcpy(Item(en, 1), polys, (items + 1) * sizeof(uint32_t));
  memcpy(Item(en, 3), texture, sizeof(texture));
  frame = Item(Entry(2, Name("Ma1aV"), SEQUEL_ANIM_TYPE, frame_size, 1), 0);
  Put32(frame + 8, KEYED); Put32(frame + 16, Name("Ma1aG")); Put32(frame + 20, 24);
  Group(Name("Ma1aV"), Name("Ma1aG"), 1, 0);
}

UTEST(sequel_convert_level, a_model_of_more_corners_than_its_polygons_offsets_reach_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  ManyItemsModel(CORNERS_FIT + 3, 1);
  ASSERT_TRUE(Convert("Ma1aV") == 0);
}

UTEST(sequel_convert_level, a_model_of_as_many_corners_as_its_polygons_offsets_reach_is_converted) {
  Level(STANDIN_CRASH_2, 0);
  ManyItemsModel(CORNERS_FIT, 1);
  ASSERT_TRUE(Convert("Ma1aV") != 0);
}

#define TRIANGLES_HELD 4096

UTEST(sequel_convert_level, a_model_of_more_triangles_than_the_converter_holds_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  ManyItemsModel(3 * (TRIANGLES_HELD + 1), 0);
  ASSERT_TRUE(Convert("Ma1aV") == 0);
}

UTEST(sequel_convert_level, a_model_of_as_many_triangles_as_the_converter_holds_is_converted) {
  Level(STANDIN_CRASH_2, 0);
  ManyItemsModel(3 * TRIANGLES_HELD, 0);
  ASSERT_TRUE(Convert("Ma1aV") != 0);
}

UTEST(sequel_convert_level, a_converted_animation_of_128_small_frames_is_borrowed) {
  entry *borrowed;

  Level(STANDIN_CRASH_2, 0);
  Anim(2, Name("Si3aV"), Name("Si1aG"), 1);
  Group(Name("Si3aV"), Name("Si1aG"), ENTRY_ITEMS_MAX, 0);
  Convert("Si3aV");
  borrowed = converted ? BorrowEntry(converted, converted_size, Name("Si3aV")) : 0;
  ASSERT_TRUE(borrowed != 0);
  free(borrowed);
}

UTEST(sequel_convert_level, an_animation_shown_as_1024_frames_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  Anim(2, Name("Si3aV"), Name("Si1aG"), 1);
  Group(Name("Si3aV"), Name("Si1aG"), BORROW_LONG_ENTRY_ITEMS_MAX, 0);
  ASSERT_TRUE(Convert("Si3aV") == 0);
}

UTEST(sequel_convert_level, an_animation_shown_as_1023_frames_is_converted) {
  Level(STANDIN_CRASH_2, 0);
  Anim(2, Name("Si3aV"), Name("Si1aG"), 1);
  Group(Name("Si3aV"), Name("Si1aG"), BORROW_LONG_ENTRY_ITEMS_MAX - 1, 0);
  ASSERT_TRUE(Convert("Si3aV") != 0);
}

UTEST(sequel_convert_level, an_animation_whose_frames_run_past_its_page_isnt_converted) {
  entry *anim;

  Level(STANDIN_CRASH_2, 0);
  anim = BorrowFindEntry(pages, sizeof(pages), Name("Si1aV"));
  anim->item_offsets[2] = 2 * PAGE_SIZE;
  ASSERT_TRUE(Convert("Si1aV") == 0);
}

UTEST(sequel_convert_level, an_animation_not_interpolated_has_its_own_frames) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si2aV");
  ASSERT_EQ(1, Converted("Si2aV") ? Converted("Si2aV")->item_count : 0);
}

UTEST(sequel_convert_level, an_interpolated_animation_has_as_many_frames_as_its_group_shows) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(3, Converted("Si1aV") ? Converted("Si1aV")->item_count : 0);
}

UTEST(sequel_convert_level, an_interpolated_animations_in_between_frame_is_halfway) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(10 + 1, FrameOf("Si1aV", 1)->vertices[0].x);
}

UTEST(sequel_convert_level, an_interpolated_animations_in_between_frame_is_halfway_up) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(30 + 1, FrameOf("Si1aV", 1)->vertices[0].y);
}

UTEST(sequel_convert_level, an_interpolated_animations_in_between_frame_is_halfway_in_depth) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(20 + 1, FrameOf("Si1aV", 1)->vertices[0].z);
}

UTEST(sequel_convert_level, an_animation_shown_as_more_frames_than_its_own_holds_its_last) {
  Level(STANDIN_CRASH_2, 0);
  Anim(2, Name("Si3aV"), Name("Si1aG"), 1);
  Group(Name("Si3aV"), Name("Si1aG"), 3, 0);
  Convert("Si3aV");
  ASSERT_EQ(3, Converted("Si3aV") ? Converted("Si3aV")->item_count : 0);
  ASSERT_EQ(10, FrameOf("Si3aV", 2)->vertices[0].x);
}

UTEST(sequel_convert_level, an_animations_frames_keep_their_own_movement_moved_with_its_first) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(44/4 - 40/4, FrameOf("Si1aV", 1)->x - FrameOf("Si1aV", 0)->x);
}

UTEST(sequel_convert_level, an_interpolated_animations_frame_after_its_in_between_is_its_next_own) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_EQ(10 + 2, FrameOf("Si1aV", 2)->vertices[0].x);
}

UTEST(sequel_convert_level, its_models_other_animations_are_converted_too) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_TRUE(Converted("Si2aV") != 0);
}

UTEST(sequel_convert_level, another_models_animation_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  Convert("Si1aV");
  ASSERT_TRUE(converted != 0);
  ASSERT_TRUE(Converted("Xx1aV") == 0);
}

UTEST(sequel_convert_level, an_animation_longer_than_a_page_is_in_pages_enough_for_it) {
  Level(STANDIN_CRASH_2, 1);
  Convert("Lo1aV");
  ASSERT_EQ(2*LONG_FRAMES - 1, Converted("Lo1aV") ? Converted("Lo1aV")->item_count : 0);
}

static entry *LevelEntry(const char *name) { return BorrowFindEntry(pages, sizeof(pages), Name(name)); }

UTEST(sequel_convert_level, an_animation_of_a_frame_short_of_its_models_vertices_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  Put32(Item(LevelEntry("Si1aV"), 0) + 8, VERTICES - 1);
  ASSERT_TRUE(Convert("Si1aV") == 0);
}

UTEST(sequel_convert_level, an_animation_converts_whatever_its_models_others_are) {
  Level(STANDIN_CRASH_2, 0);
  Put32(Item(LevelEntry("Si1aV"), 0) + 8, VERTICES - 1);
  ASSERT_TRUE(Convert("Si2aV") != 0);
}

UTEST(sequel_convert_level, a_model_naming_a_colour_it_hasnt_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  ((uint32_t*)Item(LevelEntry("Si1aG"), 1))[3] = Again(Tri(COLOURS, 1, 0));
  ASSERT_TRUE(Convert("Si1aV") == 0);
}

UTEST(sequel_convert_level, a_model_of_no_triangles_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  ((uint32_t*)Item(LevelEntry("Si1aG"), 1))[0] = END;
  ASSERT_TRUE(Convert("Si1aV") == 0);
}

UTEST(sequel_convert_level, a_crystals_colours_are_its_light_not_its_own) {
  uint8_t lit[3];
  cvtx_vertex *v;

  Level(STANDIN_CRASH_2, 0);
  Model(Name("Cry1G"));
  Anim(2, Name("Cry1V"), Name("Cry1G"), 1);
  Group(Name("Cry1V"), Name("Cry1G"), 1, 0);
  Convert("Cry1V");
  ASSERT_TRUE(SequelChange(Name("Cry1G")) != 0);
  v = &FrameOf("Cry1V", 0)->vertices[0];
  SequelLitColour(Item(LevelEntry("Cry1G"), 2) + 4*1, SequelChange(Name("Cry1G"))->light, lit);
  EXPECT_EQ(lit[0], v->r);
  EXPECT_EQ(lit[1], v->g);
  EXPECT_EQ(lit[2], v->b);
}

/* its first triangle's texture given its second point's place across, and its last two fields; its second
   untextured */
static void ConvertFirstTexture(int at_4, int at_6, int at_7) {
  uint8_t *texture;
  uint32_t *polys;
  int k;

  Level(STANDIN_CRASH_2, 0);
  texture = Item(LevelEntry("Si1aG"), 3);
  texture[4] = at_4;
  texture[6] = at_6;
  texture[7] = at_7;
  polys = (uint32_t*)Item(LevelEntry("Si1aG"), 1);
  for (k=3;k<6;k++)
    polys[k] &= ~0x1FFu;
  Convert("Si1aV");
}

UTEST(sequel_convert_level, a_triangle_whose_texture_is_in_no_colour_mode_is_left_out) {
  ConvertFirstTexture(47, 1 << 7, 1);
  ASSERT_EQ(1u, Header()->poly_count);
}

/* 45 texels wide, which crash 1 has no region for */
UTEST(sequel_convert_level, a_triangle_whose_texture_crash_1_has_no_region_for_is_drawn) {
  ConvertFirstTexture(16 + 44, 0, 0);
  ASSERT_EQ(2u, Header()->poly_count);
}

UTEST(sequel_convert_level, a_texture_crash_1_has_no_region_for_is_on_a_page_of_its_models_own) {
  ConvertFirstTexture(16 + 44, 0, 0);
  ASSERT_EQ(SequelOwnPageName(Name("Si1aG"), STANDIN_CRASH_2, 0), Header()->texinfos[0].tpage);
}

UTEST(sequel_convert_level, a_models_own_page_is_in_the_level) {
  ConvertFirstTexture(16 + 44, 0, 0);
  ASSERT_TRUE(converted != 0);
  ASSERT_TRUE(BorrowFindTexturePage(converted, converted_size, SequelOwnPageName(Name("Si1aG"), STANDIN_CRASH_2, 0))
    != 0);
}

/* Tw1aG, two triangles of a texture each; and Tw1aV, its 1 frame */
static void TwoTextures(const uint8_t textures[2][SEQUEL_TEXTURE_SIZE]) {
  const uint32_t polys[] = { Tri(1, 1, 0), Tri(2, 1, 1), Tri(3, 1, 2),
    Again(Tri(1, 2, 0)), Again(Tri(2, 2, 1)), Again(Tri(3, 2, 2)), END };
  const size_t sizes[] = { INFO_SIZE, sizeof(polys), 4*COLOURS, 2*SEQUEL_TEXTURE_SIZE, 0 };
  uint8_t *info;
  entry *en;

  en = Entry(4, Name("Tw1aG"), SEQUEL_MODEL_TYPE, sizes, 5);
  info = Item(en, 0);
  Put32(info + 0xC, Name("Si1aT")); Put32(info + 0x40, 1);
  Put32(info + 0x2C, 7); Put32(info + 0x34, 2); Put32(info + 0x38, VERTICES); Put32(info + 0x3C, COLOURS);
  memcpy(Item(en, 1), polys, sizeof(polys));
  memcpy(Item(en, 3), textures, 2*SEQUEL_TEXTURE_SIZE);
  Anim(4, Name("Tw1aV"), Name("Tw1aG"), 1);
  Group(Name("Tw1aV"), Name("Tw1aG"), 1, 0);
}

static int TexturePages(void) {
  size_t at;
  int count;

  for (at=0, count=0;at<converted_size;at+=PAGE_SIZE)
    count += ((page*)&converted[at])->type == TEXTURE_PAGE_TYPE;
  return count;
}

/* its first triangle's texture one crash 1 has no region for, its second's one it has */
UTEST(sequel_convert_level, a_model_with_a_page_of_its_own_has_every_texture_on_it_if_thats_fewer_pages) {
  const uint8_t textures[2][SEQUEL_TEXTURE_SIZE] = { { 16, 32, 0, 0, 60, 32, 0, 0, 16, 63 },
    { 16, 32, 0, 0, 47, 32, 0, 0, 16, 63 } };

  Level(STANDIN_CRASH_2, 0);
  TwoTextures(textures);
  Convert("Tw1aV");
  ASSERT_TRUE(converted != 0);
  ASSERT_EQ(1, TexturePages());
}

static void CrashAndHisSpin(int with_spin) {
  Level(STANDIN_CRASH_2, 0);
  Model(Name("Cr10G"));
  Anim(2, Name("Cr10V"), Name("Cr10G"), 1);
  Group(Name("Cr10V"), Name("Cr10G"), 1, 0);
  if (!with_spin) { return; }
  Model(Name("WiBlG"));
  Anim(2, Name("WiBlV"), Name("WiBlG"), 1);
  Group(Name("WiBlV"), Name("WiBlG"), 1, 0);
}

UTEST(sequel_convert_level, crashs_converted_level_has_his_spin_and_its_own_model) {
  CrashAndHisSpin(1);
  Convert("Cr10V");
  EXPECT_TRUE(Converted("Cr102") != 0);
  EXPECT_TRUE(Converted("WiBl2") != 0);
  EXPECT_EQ(Name("WiBl2"), FrameOf("WiBlV", 0)->tgeo);
}

UTEST(sequel_convert_level, crash_is_converted_from_a_level_without_his_spin) {
  CrashAndHisSpin(0);
  Convert("Cr10V");
  EXPECT_TRUE(Converted("Cr102") != 0);
}

UTEST(sequel_convert_level, another_models_level_hasnt_crashs_spin) {
  CrashAndHisSpin(1);
  Convert("Si1aV");
  EXPECT_TRUE(Converted("Si1a2") != 0);
  EXPECT_TRUE(Converted("WiBl2") == 0);
}

#define RIDDEN_POLAR_VERTICES 402 /* triangles of 3 of their own, the last polar's: vertices 399 to 401 */

/* crash riding polar, Cb1tG, and Cb1tV, its 1 frame */
static void RiddenPolar(void) {
  static uint32_t polys[RIDDEN_POLAR_VERTICES + 1];
  const size_t sizes[] = { INFO_SIZE, sizeof(polys), 4*COLOURS, SEQUEL_TEXTURE_SIZE, 0 };
  const size_t frame_size[] = { 24 + 3*RIDDEN_POLAR_VERTICES };
  uint8_t *info, *frame;
  entry *en;
  int i;

  for (i=0;i<RIDDEN_POLAR_VERTICES;i++)
    polys[i] = Tri(1, 0, i % 3);
  polys[RIDDEN_POLAR_VERTICES] = END;
  en = Entry(4, Name("Cb1tG"), SEQUEL_MODEL_TYPE, sizes, 5);
  info = Item(en, 0);
  Put32(info + 0x2C, RIDDEN_POLAR_VERTICES + 1); Put32(info + 0x38, RIDDEN_POLAR_VERTICES);
  Put32(info + 0x3C, COLOURS); Put32(info + 0x34, 1);
  memcpy(Item(en, 1), polys, sizeof(polys));
  frame = Item(Entry(4, Name("Cb1tV"), SEQUEL_ANIM_TYPE, frame_size, 1), 0);
  Put32(frame + 8, RIDDEN_POLAR_VERTICES); Put32(frame + 16, Name("Cb1tG")); Put32(frame + 20, 24);
  Group(Name("Cb1tV"), Name("Cb1tG"), 1, 0);
}

UTEST(sequel_convert_level, polar_is_cut_from_under_crash) {
  Level(STANDIN_CRASH_2, 0);
  RiddenPolar();
  ASSERT_TRUE(Convert("Cb1tV") != 0);
  ASSERT_EQ(1u, ((tgeo_header*)ItemOf("Cb1t2", 0))->poly_count);
}

/* its vertices across are 10 to 70 at first, each frame 2 on */
UTEST(sequel_convert_level, polars_idle_is_centred_across_where_he_stands_still) {
  const int still = 48;

  Level(STANDIN_CRASH_2, 0);
  Anim(4, Name("Cb9tV"), Name("Si1aG"), still + 2);
  Group(Name("Cb9tV"), Name("Si1aG"), still + 2, 0);
  Convert("Cb9tV");
  ASSERT_EQ(128 - (40 + 2*still), FrameOf("Cb9tV", still)->x);
}

static nsd_pte linked_page;

static nsd_pte *LinkedPage(eid_t page) {
  return &linked_page;
}

UTEST(sequel_convert_level, every_texture_of_a_converted_model_is_linked_to_its_page) {
  const uint8_t textures[2][SEQUEL_TEXTURE_SIZE] = { { 16, 32, 0, 0, 47, 32, 0, 0, 16, 63 },
    { 16, 64, 0, 0, 47, 64, 0, 0, 16, 95 } };
  tgeo_header *header;

  Level(STANDIN_CRASH_2, 0);
  TwoTextures(textures);
  Convert("Tw1aV");
  ASSERT_TRUE(converted != 0);
  header = (tgeo_header*)ItemOf("Tw1a2", 0);
  ASSERT_TRUE(StandInLinkTextures(header, LinkedPage));
  EXPECT_EQ((eid_t)&linked_page, header->texinfos[0].tpage);
  EXPECT_EQ((eid_t)&linked_page, header->texinfos[1].tpage);
}

UTEST(sequel_convert_level, an_animation_of_no_group_isnt_converted) {
  Level(STANDIN_CRASH_2, 0);
  ASSERT_TRUE(Convert("No1aV") == 0);
}

UTEST(sequel_convert_level, an_animation_whose_model_isnt_in_the_level_isnt_converted) {
  Level(STANDIN_CRASH_3, 0);
  Group(Name("Si3aV"), Name("No1aG"), 1, 0);
  Anim(2, Name("Si3aV"), Name("No1aG"), 1);
  ASSERT_TRUE(Convert("Si3aV") == 0);
}
