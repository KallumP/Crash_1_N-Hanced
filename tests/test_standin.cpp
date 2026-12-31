#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utest.h"
#include "pc/settings.h"
#include "pc/standin.h"
#include "pc/borrow.h"

UTEST(standin, each_player_is_crash_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_TRUE(StandInIsCrash(&s.models[0]));
  ASSERT_TRUE(StandInIsCrash(&s.models[1]));
}

UTEST(standin, a_players_model_is_an_animation_at_a_level) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("p2_model = BD10V@09", &s));
  ASSERT_FALSE(StandInIsCrash(&s.models[1]));
  ASSERT_STREQ("BD10V", s.models[1].anim);
  ASSERT_EQ(0x9u, s.models[1].lid);
  ASSERT_TRUE(StandInIsCrash(&s.models[0]));
}

UTEST(standin, a_level_is_given_in_hex) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("p1_model = PinSV@8", &s));
  ASSERT_EQ(0x8u, s.models[0].lid);
  ASSERT_EQ(1, SettingsParseLine("p1_model = CS1vV@1f", &s));
  ASSERT_EQ(0x1Fu, s.models[0].lid);
}

UTEST(standin, a_custom_level_isnt_a_models_level) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("BD10V@01", &model));
}

UTEST(standin, crash_sets_a_player_back_to_crash) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("p1_model = BD10V@09", &s));
  ASSERT_EQ(1, SettingsParseLine("p1_model = Crash", &s));
  ASSERT_TRUE(StandInIsCrash(&s.models[0]));
}

UTEST(standin, crash_is_written_as_crash) {
  player_model model;
  char value[STANDIN_VALUE_MAX];

  StandInParseModel("crash", &model);
  StandInFormatModel(&model, value);
  ASSERT_STREQ("crash", value);
}

UTEST(standin, a_model_is_written_as_its_animation_at_two_hex_digits_of_level) {
  player_model model;
  char value[STANDIN_VALUE_MAX];

  StandInParseModel("PinSV@8", &model);
  StandInFormatModel(&model, value);
  ASSERT_STREQ("PinSV@08", value);
  StandInParseModel("CS1vV@1F", &model);
  StandInFormatModel(&model, value);
  ASSERT_STREQ("CS1vV@1f", value);
}

UTEST(standin, a_crash_3_models_level_file_is_in_crash_3s_streams_folder) {
  player_model model;
  char path[64];

  StandInParseModel("Si10V@c3:0a", &model);
  StandInSequelLevelPath(&model, path, sizeof(path));
  ASSERT_STREQ("streams/crash3/s000000a.nsf", path);
}

UTEST(standin, a_written_model_reads_back_as_the_same_model) {
  player_model model, read;
  char value[STANDIN_VALUE_MAX];

  StandInParseModel("BD10V@09", &model);
  StandInFormatModel(&model, value);
  ASSERT_EQ(1, StandInParseModel(value, &read));
  ASSERT_STREQ(model.anim, read.anim);
  ASSERT_EQ(model.lid, read.lid);
}

UTEST(standin, a_sprite_is_an_objects_animation_at_a_level) {
  player_model model;

  ASSERT_EQ(1, StandInParseModel("FruiC#0@09", &model));
  ASSERT_TRUE(StandInIsSprite(&model));
  ASSERT_FALSE(StandInIsCrash(&model));
  ASSERT_STREQ("FruiC", model.anim);
  ASSERT_EQ(0, model.sprite);
  ASSERT_EQ(0x9u, model.lid);
  ASSERT_EQ(1, StandInParseModel("DoctC#12@03", &model));
  ASSERT_EQ(12, model.sprite);
}

UTEST(standin, a_model_isnt_a_sprite) {
  player_model model;

  StandInParseModel("BD10V@09", &model);
  ASSERT_FALSE(StandInIsSprite(&model));
  StandInParseModel("crash", &model);
  ASSERT_FALSE(StandInIsSprite(&model));
}

UTEST(standin, a_sprite_is_written_as_its_object_animation_and_level) {
  player_model model;
  char value[STANDIN_VALUE_MAX];

  StandInParseModel("FruiC#5@9", &model);
  StandInFormatModel(&model, value);
  ASSERT_STREQ("FruiC#5@09", value);
}

UTEST(standin, the_same_model_or_sprite_is_equal_and_another_isnt) {
  player_model a, b;

  StandInParseModel("FruiC#0@09", &a);
  StandInParseModel("FruiC#0@09", &b);
  ASSERT_TRUE(StandInModelsEqual(&a, &b));
  StandInParseModel("FruiC#1@09", &b);
  ASSERT_FALSE(StandInModelsEqual(&a, &b));
  StandInParseModel("BD10V@09", &a);
  StandInParseModel("BD10V@09", &b);
  ASSERT_TRUE(StandInModelsEqual(&a, &b));
  StandInParseModel("BD10V@03", &b);
  ASSERT_FALSE(StandInModelsEqual(&a, &b));
}

UTEST(standin, a_crash_2_model_names_its_game_and_level) {
  player_model model;

  ASSERT_EQ(1, StandInParseModel("Ch10V@c2:0d", &model));
  ASSERT_STREQ("Ch10V", model.anim);
  ASSERT_EQ(STANDIN_CRASH_2, model.game);
  ASSERT_EQ(0xDu, model.lid);
}

UTEST(standin, a_crash_3_model_names_its_game_and_level) {
  player_model model;

  ASSERT_EQ(1, StandInParseModel("Si12V@C3:2", &model));
  ASSERT_EQ(STANDIN_CRASH_3, model.game);
  ASSERT_EQ(0x2u, model.lid);
}

UTEST(standin, a_model_at_a_level_alone_is_crash_1s) {
  player_model model;

  StandInParseModel("BD10V@09", &model);
  ASSERT_EQ(STANDIN_CRASH_1, model.game);
}

UTEST(standin, crash_is_crash_1s) {
  player_model model;

  StandInParseModel("Ch10V@c2:0d", &model);
  StandInParseModel("crash", &model);
  ASSERT_EQ(STANDIN_CRASH_1, model.game);
}

UTEST(standin, crash_1_isnt_a_named_game) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@c1:0d", &model));
}

UTEST(standin, crash_4_isnt_a_named_game) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@c4:0d", &model));
}

UTEST(standin, a_game_named_by_another_letter_than_c_isnt_one) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@x2:0d", &model));
}

UTEST(standin, a_crash_2_or_3_level_of_no_digits_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@c2:", &model));
}

UTEST(standin, a_crash_2_or_3_level_of_three_digits_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@c2:123", &model));
}

UTEST(standin, a_crash_2_or_3_level_of_0_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@c2:0", &model));
}

UTEST(standin, a_crash_2_or_3_level_not_in_hex_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@c2:g", &model));
}

UTEST(standin, a_crash_2_or_3_game_without_a_level_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Ch10V@c2", &model));
}

UTEST(standin, a_crash_2_or_3_level_of_two_hex_digits_is_a_model) {
  player_model model;

  ASSERT_EQ(1, StandInParseModel("Ch10V@c2:ff", &model));
}

UTEST(standin, a_crash_3_level_with_a_plus_sign_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Si10V@c3:+a", &model));
}

UTEST(standin, a_crash_3_level_after_a_space_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Si10V@c3: a", &model));
}

UTEST(standin, a_crash_3_game_without_its_colon_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Si10V@c3x0a", &model));
}

UTEST(standin, a_crash_3_level_of_00_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("Si10V@c3:00", &model));
}

UTEST(standin, a_crash_1_level_with_a_plus_sign_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("BD10V@+9", &model));
}

UTEST(standin, a_crash_1_level_after_a_space_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("BD10V@ 9", &model));
}

UTEST(standin, a_crash_2_or_3_sprite_isnt_a_model) {
  player_model model;

  ASSERT_FALSE(StandInParseModel("FruiC#0@c2:02", &model));
}

UTEST(standin, a_crash_2_or_3_model_is_written_with_its_game) {
  player_model model;
  char value[STANDIN_VALUE_MAX];

  StandInParseModel("Si12V@C3:2", &model);
  StandInFormatModel(&model, value);
  ASSERT_STREQ("Si12V@c3:02", value);
}

UTEST(standin, an_animation_of_another_games_isnt_the_same_model) {
  player_model a, b;

  StandInParseModel("Ch10V@c2:0d", &a);
  StandInParseModel("Ch10V@c3:0d", &b);
  ASSERT_FALSE(StandInModelsEqual(&a, &b));
}

static int Rejected(const char *line) {
  pc_settings s;

  SettingsReset(&s);
  return SettingsParseLine(line, &s) == -1 && StandInIsCrash(&s.models[0]);
}

UTEST(standin, a_model_that_isnt_an_animation_at_a_level_is_rejected) {
  ASSERT_TRUE(Rejected("p1_model = BD10V"));         /* no level */
  ASSERT_TRUE(Rejected("p1_model = BD10G@09"));      /* a model, not an animation */
  ASSERT_TRUE(Rejected("p1_model = BD1V@09"));       /* too short a name */
  ASSERT_TRUE(Rejected("p1_model = BD10xV@09"));     /* too long */
  ASSERT_TRUE(Rejected("p1_model = BD.0V@09"));      /* not a name's letter */
  ASSERT_TRUE(Rejected("p1_model = BD10V@"));
  ASSERT_TRUE(Rejected("p1_model = BD10V@0"));       /* no level 0 */
  ASSERT_TRUE(Rejected("p1_model = BD10V@3a"));      /* past the last level */
  ASSERT_TRUE(Rejected("p1_model = BD10V@9z"));
  ASSERT_TRUE(Rejected("p1_model = BD10V@009"));
}

UTEST(standin, a_sprite_that_isnt_an_objects_animation_at_a_level_is_rejected) {
  ASSERT_TRUE(Rejected("p1_model = FruiV#0@09"));     /* an animation, not an object's code */
  ASSERT_TRUE(Rejected("p1_model = FruiC#@09"));      /* no animation number */
  ASSERT_TRUE(Rejected("p1_model = FruiC#x@09"));
  ASSERT_TRUE(Rejected("p1_model = FruiC#100@09"));   /* more than an object has */
  ASSERT_TRUE(Rejected("p1_model = FruiC#-1@09"));
  ASSERT_TRUE(Rejected("p1_model = FruiC#0"));        /* no level */
  ASSERT_TRUE(Rejected("p1_model = FruiC@09"));       /* an object's code, but no animation */
}

/* a model with two textured polygon kinds, on pages WillT and BA10T, and a flat-coloured one between;
   texinfo_count counts their words. what follows them only looks like another */
static uint32_t model_words[64];
static tgeo_header *model = reinterpret_cast<tgeo_header*>(model_words);
static nsd_pte will_page, box_page;
static int has_box_page, has_will_page;

static tgeo_texinfo *Textured(uint8_t *at, char *page) {
  tgeo_texinfo *info;

  info = reinterpret_cast<tgeo_texinfo*>(at);
  info->type = 1;
  info->tpage = NSStringToEID(page);
  return info;
}

static tgeo_texinfo *first, *second, *past;
static tgeo_colinfo *flat;

static void Model() {
  uint8_t *at;

  memset(model_words, 0, sizeof(model_words));
  model->texinfo_count = (2*sizeof(tgeo_texinfo) + sizeof(tgeo_colinfo)) / sizeof(uint32_t);
  at = reinterpret_cast<uint8_t*>(model->texinfos);
  first = Textured(at, "WillT");
  at += sizeof(tgeo_texinfo);
  flat = reinterpret_cast<tgeo_colinfo*>(at);
  flat->type = 0;
  flat->r = 0x12;
  at += sizeof(tgeo_colinfo);
  second = Textured(at, "BA10T");
  at += sizeof(tgeo_texinfo);
  past = Textured(at, "WillT");
  has_box_page = 1;
  has_will_page = 1;
}

static nsd_pte *Probe(eid_t tpage) {
  if (tpage == NSStringToEID("WillT") && has_will_page) { return &will_page; }
  if (tpage == NSStringToEID("BA10T") && has_box_page) { return &box_page; }
  return 0;
}

UTEST(standin, each_textured_polygon_links_to_its_page_in_the_level) {
  Model();
  ASSERT_EQ(1, StandInLinkTextures(model, Probe));
  ASSERT_TRUE(first->tpage == (uint32_t)&will_page);
  ASSERT_TRUE(second->tpage == (uint32_t)&box_page);
}

UTEST(standin, a_flat_coloured_polygon_needs_no_page) {
  Model();
  ASSERT_EQ(1, StandInLinkTextures(model, Probe));
  ASSERT_TRUE(flat->type == 0);
  ASSERT_TRUE(flat->r == 0x12);
}

UTEST(standin, a_page_the_level_hasnt_links_none) {
  Model();
  has_box_page = 0;
  ASSERT_EQ(0, StandInLinkTextures(model, Probe));
  ASSERT_TRUE(first->tpage == NSStringToEID("WillT"));
  ASSERT_TRUE(second->tpage == NSStringToEID("BA10T"));
}

UTEST(standin, a_stand_in_is_drawn_from_both_sides) {
  Model();
  StandInDrawBothSides(model);
  ASSERT_TRUE(first->no_cull == 1);
  ASSERT_TRUE(flat->no_cull == 1);
  ASSERT_TRUE(second->no_cull == 1);
}

UTEST(standin, drawing_from_both_sides_keeps_a_polygons_texture) {
  Model();
  StandInDrawBothSides(model);
  ASSERT_TRUE(first->type == 1);
  ASSERT_TRUE(first->tpage == NSStringToEID("WillT"));
  ASSERT_TRUE(flat->type == 0);
  ASSERT_TRUE(flat->r == 0x12);
  ASSERT_TRUE(second->tpage == NSStringToEID("BA10T"));
}

UTEST(standin, linking_touches_nothing_past_the_texture_infos) {
  Model();
  ASSERT_EQ(1, StandInLinkTextures(model, Probe));
  ASSERT_TRUE(past->tpage == NSStringToEID("WillT"));
}

UTEST(standin, drawing_from_both_sides_touches_nothing_past_the_texture_infos) {
  Model();
  StandInDrawBothSides(model);
  ASSERT_TRUE(past->no_cull == 0);
}

/* the aku aku box (BD10V/BD10G): a cube with no polygons on its back, z=64, as the camera never sees it */
#define BOX_VERTICES 8
#define BOX_POLYS    10
#define BOX_INFO_WORDS 30

static const uint8_t box_verts[BOX_VERTICES][3] = {
  {64,64,192}, {64,192,192}, {192,192,192}, {192,64,192}, {64,192,64}, {192,192,64}, {64,64,64}, {192,64,64}
};
static const uint16_t box_polys[BOX_POLYS+2][4] = { /* vertex byte offsets, texinfo word */
  {6,12,0,0}, {12,18,0,3},   /* z=192, the front */
  {24,30,6,6}, {30,12,6,9},  /* y=192 */
  {30,42,12,12}, {42,18,12,15}, /* x=192 */
  {36,0,42,18}, {0,18,42,21},   /* y=64 */
  {24,6,36,24}, {6,0,36,27},    /* x=64 */
  {30,24,42,0}, {24,36,42,3},   /* z=64, the back, as closing it gives: the front turned half round */
};

static uint32_t frame_words[32], box_words[128];
static svtx_frame *box_frame = reinterpret_cast<svtx_frame*>(frame_words);
static entry *box = reinterpret_cast<entry*>(box_words);

static void BoxFrame() {
  int i;

  memset(frame_words, 0, sizeof(frame_words));
  box_frame->length = BOX_VERTICES;
  for (i=0;i<BOX_VERTICES;i++) {
    box_frame->vertices[i].x = box_verts[i][0];
    box_frame->vertices[i].y = box_verts[i][1];
    box_frame->vertices[i].z = box_verts[i][2];
  }
}

static tgeo_polygon *Polys(entry *en) {
  return reinterpret_cast<tgeo_polygon*>(reinterpret_cast<uint8_t*>(en) + en->item_offsets[1]);
}

static tgeo_header *Header(entry *en) {
  return reinterpret_cast<tgeo_header*>(reinterpret_cast<uint8_t*>(en) + en->item_offsets[0]);
}

/* the box as read: its items offsets from its start */
static void Box(int poly_count) {
  tgeo_polygon *polys;
  uint32_t *infos;
  int i;

  memset(box_words, 0, sizeof(box_words));
  box->magic = MAGIC_ENTRY;
  box->eid = NSStringToEID("BD10G");
  box->type = 2;
  box->item_count = 2;
  box->item_offsets[0] = sizeof(entry) + 3*sizeof(uint32_t);
  box->item_offsets[1] = box->item_offsets[0] + sizeof(tgeo_header) + BOX_INFO_WORDS*sizeof(uint32_t);
  box->item_offsets[2] = box->item_offsets[1] + poly_count*sizeof(tgeo_polygon);
  Header(box)->poly_count = poly_count;
  Header(box)->texinfo_count = BOX_INFO_WORDS;
  infos = reinterpret_cast<uint32_t*>(Header(box)->texinfos);
  for (i=0;i<BOX_INFO_WORDS;i++)
    infos[i] = 0x1000 + i;
  polys = Polys(box);
  for (i=0;i<poly_count;i++) {
    polys[i].a_idx = box_polys[i][0];
    polys[i].b_idx = box_polys[i][1];
    polys[i].c_idx = box_polys[i][2];
    polys[i].texinfo_idx = box_polys[i][3];
  }
  BoxFrame();
}

static int SamePoly(tgeo_polygon *poly, int idx) {
  return poly->a_idx == box_polys[idx][0] && poly->b_idx == box_polys[idx][1]
    && poly->c_idx == box_polys[idx][2] && poly->texinfo_idx == box_polys[idx][3];
}

UTEST(standin, an_open_box_gets_its_missing_side_from_the_opposite_one_turned_half_round) {
  entry *closed;

  Box(BOX_POLYS);
  closed = StandInClosedModel(box, box_frame);
  ASSERT_TRUE(closed != 0);
  ASSERT_EQ((uint32_t)BOX_POLYS+2, Header(closed)->poly_count);
  ASSERT_EQ((uint32_t)(BOX_POLYS+2)*sizeof(tgeo_polygon), closed->item_offsets[2] - closed->item_offsets[1]);
  ASSERT_TRUE(SamePoly(&Polys(closed)[BOX_POLYS], BOX_POLYS));
  ASSERT_TRUE(SamePoly(&Polys(closed)[BOX_POLYS+1], BOX_POLYS+1));
  free(closed);
}

UTEST(standin, a_closed_box_keeps_its_own_polygons_and_textures) {
  entry *closed;
  int i;

  Box(BOX_POLYS);
  closed = StandInClosedModel(box, box_frame);
  ASSERT_TRUE(closed != 0);
  ASSERT_EQ(box->eid, closed->eid);
  ASSERT_EQ(0, memcmp(Header(box)->texinfos, Header(closed)->texinfos, BOX_INFO_WORDS*sizeof(uint32_t)));
  for (i=0;i<BOX_POLYS;i++)
    ASSERT_TRUE(SamePoly(&Polys(closed)[i], i));
  free(closed);
}

UTEST(standin, an_open_box_whose_edges_dont_match_is_left_open) {
  Box(BOX_POLYS);
  box_frame->vertices[7].z = 70; /* a back corner short of the back, which the turned front would use */
  ASSERT_TRUE(StandInClosedModel(box, box_frame) == 0);
}

UTEST(standin, a_box_with_every_side_isnt_closed) {
  Box(BOX_POLYS+2);
  ASSERT_TRUE(StandInClosedModel(box, box_frame) == 0);
}

UTEST(standin, a_model_with_no_polygons_on_its_sides_isnt_closed) {
  Box(1);
  box_frame->vertices[0].z = 128; /* the front's first polygon, slanted off it */
  ASSERT_TRUE(StandInClosedModel(box, box_frame) == 0);
}

UTEST(standin, a_model_misses_no_pages_the_level_has) {
  eid_t missing[STANDIN_PAGES_MAX];

  Model();
  ASSERT_EQ(0, StandInMissingPages(model, Probe, missing));
}

UTEST(standin, a_model_misses_the_pages_the_level_hasnt) {
  eid_t missing[STANDIN_PAGES_MAX];

  Model();
  has_box_page = 0;
  ASSERT_EQ(1, StandInMissingPages(model, Probe, missing));
  ASSERT_EQ(NSStringToEID("BA10T"), missing[0]);
}

UTEST(standin, a_missing_page_is_named_once_however_many_polygons_use_it) {
  eid_t missing[STANDIN_PAGES_MAX];

  Model();
  model->texinfo_count += sizeof(tgeo_texinfo) / sizeof(uint32_t); /* past, on WillT too, is one of them */
  has_will_page = 0;
  has_box_page = 0;
  ASSERT_EQ(2, StandInMissingPages(model, Probe, missing));
  ASSERT_EQ(NSStringToEID("WillT"), missing[0]);
  ASSERT_EQ(NSStringToEID("BA10T"), missing[1]);
}

UTEST(standin, a_model_missing_more_pages_than_it_can_borrow_misses_too_many) {
  eid_t missing[STANDIN_PAGES_MAX];
  tgeo_texinfo *infos;
  char name[6];
  int i;

  memset(model_words, 0, sizeof(model_words));
  infos = reinterpret_cast<tgeo_texinfo*>(model->texinfos);
  for (i=0;i<=STANDIN_PAGES_MAX;i++) {
    sprintf(name, "Pag%dT", i);
    Textured(reinterpret_cast<uint8_t*>(&infos[i]), name);
  }
  model->texinfo_count = (STANDIN_PAGES_MAX+1) * sizeof(tgeo_texinfo) / sizeof(uint32_t);
  ASSERT_EQ(-1, StandInMissingPages(model, Probe, missing));
}

/* an object's animations: a model's, a 3-frame sprite, a 2-frame fragment animation of 2 fragments each, a 1-frame
   sprite */
static uint32_t anim_words[64];
static uint8_t *anims = reinterpret_cast<uint8_t*>(anim_words);
static size_t anims_size;

static gool_anim *AnimAt(size_t at, int type, int frames) {
  gool_anim *anim;

  anim = reinterpret_cast<gool_anim*>(&anims[at]);
  anim->type = type;
  anim->length = frames;
  return anim;
}

static void Anims() {
  size_t at;

  memset(anim_words, 0, sizeof(anim_words));
  at = 0;
  AnimAt(at, GOOL_ANIM_TYPE_VTX, 1)->eid = NSStringToEID("WD10V");
  at += sizeof(gool_vertex_anim);
  AnimAt(at, GOOL_ANIM_TYPE_SPRITE, 3)->s.tpage = NSStringToEID("WillT");
  at += sizeof(gool_sprite_anim) + 3*sizeof(texinfo2);
  AnimAt(at, GOOL_ANIM_TYPE_FRAG, 2)->r.frag_count = 2;
  at += sizeof(gool_frag_anim) + 2*2*sizeof(gool_frag);
  AnimAt(at, GOOL_ANIM_TYPE_SPRITE, 1)->s.tpage = NSStringToEID("BA10T");
  at += sizeof(gool_sprite_anim) + sizeof(texinfo2);
  anims_size = at;
}

UTEST(standin, an_objects_sprite_is_found_by_its_number) {
  gool_sprite_anim *sprite;

  Anims();
  sprite = StandInSpriteAnim(anims, anims_size, 1);
  ASSERT_TRUE(sprite != 0);
  ASSERT_EQ(NSStringToEID("WillT"), sprite->tpage);
  ASSERT_EQ(3, sprite->length);
}

UTEST(standin, an_objects_sprite_is_found_past_models_and_fragments) {
  gool_sprite_anim *sprite;

  Anims();
  sprite = StandInSpriteAnim(anims, anims_size, 3);
  ASSERT_TRUE(sprite != 0);
  ASSERT_EQ(NSStringToEID("BA10T"), sprite->tpage);
}

UTEST(standin, an_animation_that_isnt_a_sprite_isnt_one) {
  Anims();
  ASSERT_TRUE(StandInSpriteAnim(anims, anims_size, 0) == 0);
  ASSERT_TRUE(StandInSpriteAnim(anims, anims_size, 2) == 0);
}

UTEST(standin, a_sprite_of_no_frames_isnt_one) {
  Anims();
  AnimAt(0, GOOL_ANIM_TYPE_SPRITE, 0);
  ASSERT_TRUE(StandInSpriteAnim(anims, anims_size, 0) == 0);
}

UTEST(standin, an_animation_past_the_last_isnt_found) {
  Anims();
  ASSERT_TRUE(StandInSpriteAnim(anims, anims_size, 4) == 0);
  ASSERT_TRUE(StandInSpriteAnim(anims, anims_size - 4, 3) == 0); /* cut short */
}

UTEST(standin, no_animation_is_found_past_one_that_cant_be_walked) {
  Anims();
  AnimAt(sizeof(gool_vertex_anim), GOOL_ANIM_TYPE_TEXT, 3);
  ASSERT_TRUE(StandInSpriteAnim(anims, anims_size, 3) == 0);
}

/* a frame of two vertices: its low and its high */
static uint32_t stand_in_words[16];
static svtx_frame *stand_in_frame = reinterpret_cast<svtx_frame*>(stand_in_words);

static void TwoVertexFrame(svtx_frame *frame, int32_t y, uint8_t low, uint8_t high) {
  memset(frame, 0, sizeof(svtx_frame) + 2*sizeof(svtx_vertex));
  frame->length = 2;
  frame->y = y;
  frame->vertices[0].y = high;
  frame->vertices[1].y = low;
}

UTEST(standin, a_model_of_crashs_scale_stands_where_his_feet_are_as_he_stands) {
  TwoVertexFrame(stand_in_frame, 128, 10, 90);
  ASSERT_EQ(-1, STANDIN_CRASH_FEET_Y);
  ASSERT_EQ(STANDIN_CRASH_FEET_Y + 128 - 10, StandInFloorY(stand_in_frame, STANDIN_CRASH_SCALE));
}

UTEST(standin, a_model_of_another_scale_stands_where_his_feet_are_by_its_own_scale) {
  TwoVertexFrame(stand_in_frame, 128, 10, 90);
  ASSERT_EQ(STANDIN_CRASH_FEET_Y*2 + 128 - 10, StandInFloorY(stand_in_frame, STANDIN_CRASH_SCALE/2));
}

UTEST(standin, a_models_height_is_rounded_to_the_nearest) {
  TwoVertexFrame(stand_in_frame, 128, 10, 90);
  /* -1 * 4800 / 7200 is -0.67: -1 */
  ASSERT_EQ(-1 + 128 - 10, StandInFloorY(stand_in_frame, 7200));
}

/* a level's pages: animations drawn with Pinstripe's model and others, and a code entry */
#define LEVEL_PAGES 3
#define ANIM_TYPE 1
#define COLOURED_ANIM_TYPE 20
#define CODE_TYPE 11

static uint8_t level_pages[LEVEL_PAGES * PAGE_SIZE];

static page *LevelPage(int idx) {
  page *pg;

  pg = reinterpret_cast<page*>(&level_pages[idx * PAGE_SIZE]);
  pg->magic = MAGIC_PAGE;
  pg->type = 0;
  return pg;
}

/* an entry of one item, a frame drawn with model */
static void LevelEntry(page *pg, uint32_t offset, char *name, int type, char *model) {
  entry *en;
  svtx_frame *frame;

  pg->entry_offsets[pg->entry_count++] = offset;
  en = reinterpret_cast<entry*>(reinterpret_cast<uint8_t*>(pg) + offset);
  en->magic = MAGIC_ENTRY;
  en->eid = NSStringToEID(name);
  en->type = type;
  en->item_count = 1;
  en->item_offsets[0] = sizeof(entry) + 2*sizeof(uint32_t);
  en->item_offsets[1] = en->item_offsets[0] + sizeof(svtx_frame);
  frame = reinterpret_cast<svtx_frame*>(reinterpret_cast<uint8_t*>(en) + en->item_offsets[0]);
  frame->tgeo = NSStringToEID(model);
}

static void LevelPages() {
  page *pg;

  memset(level_pages, 0, sizeof(level_pages));
  pg = LevelPage(0);
  LevelEntry(pg, 0x100, "PinSV", ANIM_TYPE, "Pin1G");
  LevelEntry(pg, 0x400, "Cr19V", ANIM_TYPE, "Cr19G");
  LevelEntry(pg, 0x700, "PinsC", CODE_TYPE, "Pin1G"); /* not an animation, whatever it holds */
  pg = LevelPage(1);
  LevelEntry(pg, 0x100, "PiL1V", ANIM_TYPE, "Pin1G");
  LevelEntry(pg, 0x400, "PiGlV", COLOURED_ANIM_TYPE, "Pin1G");
}

UTEST(standin, a_models_animations_are_those_drawn_with_it_in_its_level) {
  eid_t anims[8];

  LevelPages();
  ASSERT_EQ(3, StandInModelAnims(level_pages, sizeof(level_pages), NSStringToEID("Pin1G"), anims, 8));
  ASSERT_EQ(NSStringToEID("PinSV"), anims[0]);
  ASSERT_EQ(NSStringToEID("PiL1V"), anims[1]);
  ASSERT_EQ(NSStringToEID("PiGlV"), anims[2]);
}

UTEST(standin, a_model_has_no_more_animations_than_asked_for) {
  eid_t anims[8];

  LevelPages();
  ASSERT_EQ(2, StandInModelAnims(level_pages, sizeof(level_pages), NSStringToEID("Pin1G"), anims, 2));
}

UTEST(standin, a_model_not_in_the_level_has_no_animations) {
  eid_t anims[8];

  LevelPages();
  ASSERT_EQ(0, StandInModelAnims(level_pages, sizeof(level_pages), NSStringToEID("KS1xG"), anims, 8));
}

/* Si12V in a long page of 2, its frame in its second; Si72V inside its room, not a page; Si82V after it */
static void LongPageLevel(void) {
  page *pg;
  entry *en;

  memset(level_pages, 0, sizeof(level_pages));
  LevelEntry(LevelPage(1), 0x100, "Si72V", COLOURED_ANIM_TYPE, "Si12G"); /* inside the long page: not a page */
  pg = LevelPage(0);
  pg->type = BORROW_LONG_PAGE_TYPE;
  pg->pgid = 2;
  LevelEntry(pg, 0x100, "Si12V", COLOURED_ANIM_TYPE, "Si12G");
  en = reinterpret_cast<entry*>(reinterpret_cast<uint8_t*>(pg) + 0x100);
  en->item_offsets[0] = PAGE_SIZE + 0x100; /* its frame in its second page */
  en->item_offsets[1] = en->item_offsets[0] + sizeof(svtx_frame);
  reinterpret_cast<svtx_frame*>(reinterpret_cast<uint8_t*>(en) + en->item_offsets[0])->tgeo = NSStringToEID("Si12G");
  LevelEntry(LevelPage(2), 0x100, "Si82V", COLOURED_ANIM_TYPE, "Si12G");
}

UTEST(standin, a_models_animation_in_a_long_page_is_found) {
  eid_t anims[8];

  LongPageLevel();
  StandInModelAnims(level_pages, sizeof(level_pages), NSStringToEID("Si12G"), anims, 8);
  ASSERT_EQ(NSStringToEID("Si12V"), anims[0]);
}

UTEST(standin, a_models_animation_after_a_long_page_is_found) {
  eid_t anims[8];

  LongPageLevel();
  StandInModelAnims(level_pages, sizeof(level_pages), NSStringToEID("Si12G"), anims, 8);
  ASSERT_EQ(NSStringToEID("Si82V"), anims[1]);
}

UTEST(standin, an_animation_inside_a_long_pages_room_isnt_found) {
  eid_t anims[8];

  LongPageLevel();
  ASSERT_EQ(2, StandInModelAnims(level_pages, sizeof(level_pages), NSStringToEID("Si12G"), anims, 8));
}

static int CrashMove(char *anim) {
  return StandInCrashMove(anim);
}

UTEST(standin, crash_runs_jumps_falls_and_spins_by_his_animation) {
  ASSERT_EQ(STANDIN_MOVE_RUN, CrashMove("WiWaV"));
  ASSERT_EQ(STANDIN_MOVE_JUMP, CrashMove("WiJuV"));
  ASSERT_EQ(STANDIN_MOVE_JUMP, CrashMove("WiJSV"));
  ASSERT_EQ(STANDIN_MOVE_FALL, CrashMove("WiF1V"));
  ASSERT_EQ(STANDIN_MOVE_FALL, CrashMove("WiF2V"));
  ASSERT_EQ(STANDIN_MOVE_SPIN, CrashMove("WiBlV"));
  ASSERT_EQ(STANDIN_MOVE_SPIN, CrashMove("WiGSV"));
}

UTEST(standin, crash_dies_in_his_death_animations_and_models) {
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WiD1V"));
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WiDPV"));
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WF10V")); /* burnt */
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WT20V"));
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WW30V")); /* drowned */
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WS10V"));
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WiK1V")); /* killed */
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WiK4V"));
}

UTEST(standin, crash_runs_as_he_rides_the_hog) {
  ASSERT_EQ(STANDIN_MOVE_RUN, CrashMove("WH1hV"));
  ASSERT_EQ(STANDIN_MOVE_RUN, CrashMove("WH2hV"));
}

UTEST(standin, crash_dies_as_he_and_the_hog_crash) {
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WHahV"));
  ASSERT_EQ(STANDIN_MOVE_DEATH, CrashMove("WHbhV"));
}

UTEST(standin, a_model_riding_the_hog_is_idle) {
  ASSERT_EQ(STANDIN_MOVE_IDLE, StandInRiderMove("WH1hV"));
}

UTEST(standin, a_model_riding_something_that_jumps_jumps_too) {
  ASSERT_EQ(STANDIN_MOVE_JUMP, StandInRiderMove("WiJuV"));
}

UTEST(standin, a_model_riding_the_hog_dies_with_it) {
  ASSERT_EQ(STANDIN_MOVE_DEATH, StandInRiderMove("WHahV"));
}

UTEST(standin, crash_is_idle_in_any_other_animation) {
  ASSERT_EQ(STANDIN_MOVE_IDLE, CrashMove("WiS1V"));
  ASSERT_EQ(STANDIN_MOVE_IDLE, CrashMove("WiI3V"));
  ASSERT_EQ(STANDIN_MOVE_IDLE, CrashMove("WiFrV")); /* a fidget */
  ASSERT_EQ(STANDIN_MOVE_IDLE, CrashMove("Ww10V")); /* warping in */
  ASSERT_EQ(STANDIN_MOVE_IDLE, CrashMove("WiC0V"));
}

UTEST(standin, pinstripe_has_an_animation_for_each_move) {
  ASSERT_STREQ("PiG3V", StandInCharacterAnim("Pin1G", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("PiG2V", StandInCharacterAnim("Pin1G", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("PiF2V", StandInCharacterAnim("Pin1G", STANDIN_MOVE_JUMP, 0));
  ASSERT_STREQ("PiF2V", StandInCharacterAnim("Pin1G", STANDIN_MOVE_FALL, 0));
  ASSERT_STREQ("PiG3V", StandInCharacterAnim("Pin1G", STANDIN_MOVE_SPIN, 0));
  ASSERT_STREQ("PiF2V", StandInCharacterAnim("Pin1G", STANDIN_MOVE_DEATH, 0));
  ASSERT_TRUE(StandInCharacterAnim("Pin1G", STANDIN_MOVE_IDLE, 1) == 0);
}

UTEST(standin, koala_kongs_idle_is_his_fights_opening) {
  static const char *idle[] = { "KS1xV", "KS2xV", "KS3xV", "KS4xV", "KS5xV", "KS6xV", "KS7xV", "KS8xV" };
  int i;

  for (i=0;i<8;i++)
    ASSERT_STREQ(idle[i], StandInCharacterAnim("KS1xG", STANDIN_MOVE_IDLE, i));
}

UTEST(standin, koala_kong_has_an_animation_for_each_other_move) {
  ASSERT_STREQ("KH1xV", StandInCharacterAnim("KS1xG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("KS6xV", StandInCharacterAnim("KS1xG", STANDIN_MOVE_SPIN, 0));
  ASSERT_STREQ("KS3xV", StandInCharacterAnim("KS1xG", STANDIN_MOVE_JUMP, 0));
  ASSERT_STREQ("KS3xV", StandInCharacterAnim("KS1xG", STANDIN_MOVE_FALL, 0));
  ASSERT_STREQ("KS3xV", StandInCharacterAnim("KS1xG", STANDIN_MOVE_DEATH, 0));
}

UTEST(standin, crash_3s_coco_stands_hands_on_hips_looking_round) {
  ASSERT_STREQ("Sd4aV", StandInCharacterAnim("Si103", STANDIN_MOVE_IDLE, 0));
}

UTEST(standin, crash_3s_coco_walks_as_she_runs) {
  ASSERT_STREQ("Si20V", StandInCharacterAnim("Si103", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, crash_3s_coco_hops_as_she_jumps_and_holds_its_top_as_she_falls) {
  ASSERT_STREQ("Si50V:0-12", StandInCharacterAnim("Si103", STANDIN_MOVE_JUMP, 0));
  ASSERT_STREQ("Si50V:12-12", StandInCharacterAnim("Si103", STANDIN_MOVE_FALL, 0));
}

UTEST(standin, crash_3s_coco_twirls_as_she_spins) {
  ASSERT_STREQ("Si60V", StandInCharacterAnim("Si103", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, crash_3s_coco_stands_still_hands_on_hips_as_she_dies) {
  ASSERT_STREQ("Sd4aV:0-0", StandInCharacterAnim("Si103", STANDIN_MOVE_DEATH, 0));
}

UTEST(standin, fake_crash_shuffles_as_he_stands) {
  ASSERT_STREQ("FC10V:48-109", StandInCharacterAnim("FC103", STANDIN_MOVE_IDLE, 0));
}

UTEST(standin, fake_crash_dances_as_he_runs) {
  ASSERT_STREQ("FC10V:0-47", StandInCharacterAnim("FC103", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, fake_crash_holds_his_arms_out_as_he_spins) {
  ASSERT_STREQ("FC10V:100-104", StandInCharacterAnim("FC103", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, crash_2_and_3s_crashes_spin_as_a_whirlwind_drawn_with_a_model_of_its_own) {
  EXPECT_STREQ("WiBlV", StandInCharacterAnim("Cr102", STANDIN_MOVE_SPIN, 0));
  EXPECT_STREQ("WiBlV", StandInCharacterAnim("Cr103", STANDIN_MOVE_SPIN, 0));
  EXPECT_TRUE(StandInDrawnWithOwnModel("WiBl2"));
  EXPECT_TRUE(StandInDrawnWithOwnModel("WiBl3"));
}

UTEST(standin, crash_2s_crash_runs_with_his_own_run) {
  ASSERT_STREQ("CrR0V", StandInCharacterAnim("Cr102", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, crash_2s_penguin_flaps_as_it_jumps) {
  ASSERT_STREQ("Pe3eV:7-21", StandInCharacterAnim("Pe2e2", STANDIN_MOVE_JUMP, 0));
}

UTEST(standin, crash_2s_monkey_juggles_as_it_stands_not_as_crash_1s_does) {
  ASSERT_STREQ("Mo1fV", StandInCharacterAnim("Mo1f2", STANDIN_MOVE_IDLE, 0));
}

UTEST(standin, crash_2s_crash_starts_as_he_dies) {
  ASSERT_STREQ("CrD1V", StandInCharacterAnim("Cr102", STANDIN_MOVE_DEATH, 0));
}

UTEST(standin, crash_2s_crash_ends_his_death_slumped) {
  ASSERT_STREQ("CrD2V", StandInCharacterAnim("Cr102", STANDIN_MOVE_DEATH, 1));
}

UTEST(standin, crash_2s_cortex_flies_on_his_jetpack_as_he_stands) {
  ASSERT_STREQ("Co07V", StandInCharacterAnim("Co072", STANDIN_MOVE_IDLE, 0));
}

UTEST(standin, crash_2s_cortex_flies_on_his_jetpack_as_he_runs) {
  ASSERT_STREQ("Co07V", StandInCharacterAnim("Co072", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, crash_2s_tiny_leaps_along_as_he_runs) {
  EXPECT_STREQ("Tj13V", StandInCharacterAnim("Tz132", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, crash_3s_tiny_crouches_leaps_and_lands_as_he_runs) {
  EXPECT_STREQ("Tj26V", StandInCharacterAnim("TT163", STANDIN_MOVE_RUN, 0));
  EXPECT_STREQ("Tj36V", StandInCharacterAnim("TT163", STANDIN_MOVE_RUN, 1));
  EXPECT_STREQ("Tj46V", StandInCharacterAnim("TT163", STANDIN_MOVE_RUN, 2));
}

UTEST(standin, each_tiny_springs_up_as_he_jumps_and_holds_its_top_as_he_falls) {
  EXPECT_STREQ("Tj13V:10-24", StandInCharacterAnim("Tz132", STANDIN_MOVE_JUMP, 0));
  EXPECT_STREQ("Tj13V:24-24", StandInCharacterAnim("Tz132", STANDIN_MOVE_FALL, 0));
  EXPECT_STREQ("Tj36V:12-22", StandInCharacterAnim("TT163", STANDIN_MOVE_JUMP, 0));
  EXPECT_STREQ("Tj36V:22-22", StandInCharacterAnim("TT163", STANDIN_MOVE_FALL, 0));
}

UTEST(standin, each_tinys_leaps_are_low) {
  EXPECT_TRUE(StandInLeapsLow("Tz132"));
  EXPECT_TRUE(StandInLeapsLow("TT163"));
  EXPECT_FALSE(StandInLeapsLow("Frob3"));
}

UTEST(standin, tiny_tiger_stands_in_three_animations_in_turn) {
  EXPECT_STREQ("Tz23V", StandInCharacterAnim("Tz132", STANDIN_MOVE_IDLE, 0));
  EXPECT_STREQ("Tz33V", StandInCharacterAnim("Tz132", STANDIN_MOVE_IDLE, 1));
  EXPECT_STREQ("Tz43V", StandInCharacterAnim("Tz132", STANDIN_MOVE_IDLE, 2));
}

UTEST(standin, dingodile_leans_back_as_he_spins) {
  ASSERT_STREQ("Dio3V", StandInCharacterAnim("Di133", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, crash_3s_frog_stands_still_and_hops_as_it_runs) {
  EXPECT_STREQ("FrobV:0-0", StandInCharacterAnim("Frob3", STANDIN_MOVE_IDLE, 0));
  EXPECT_STREQ("FrobV:10-28", StandInCharacterAnim("Frob3", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, crash_3s_cobra_faces_forward_as_it_jumps_spins_and_dies) {
  EXPECT_STREQ("Cb1AV:44-44", StandInCharacterAnim("CbrA3", STANDIN_MOVE_JUMP, 0));
  EXPECT_STREQ("Cb1AV:44-44", StandInCharacterAnim("CbrA3", STANDIN_MOVE_SPIN, 0));
  EXPECT_STREQ("Cb1AV:44-44", StandInCharacterAnim("CbrA3", STANDIN_MOVE_DEATH, 0));
}

UTEST(standin, a_jump_or_spin_starts_from_its_first_frame) {
  EXPECT_TRUE(StandInStartsAfresh("Cr102", STANDIN_MOVE_JUMP));
  EXPECT_TRUE(StandInStartsAfresh("Cr103", STANDIN_MOVE_SPIN));
  EXPECT_TRUE(StandInStartsAfresh("Pin1G", STANDIN_MOVE_JUMP));
  EXPECT_TRUE(StandInStartsAfresh("KS1xG", STANDIN_MOVE_SPIN));
}

UTEST(standin, an_idle_goes_round_and_round) {
  ASSERT_FALSE(StandInStartsAfresh("Cr102", STANDIN_MOVE_IDLE));
}

UTEST(standin, a_run_goes_round_as_an_idle_does) {
  ASSERT_FALSE(StandInStartsAfresh("Pin1G", STANDIN_MOVE_RUN));
}

UTEST(standin, a_move_the_same_as_the_idle_carries_on_with_it) {
  EXPECT_FALSE(StandInStartsAfresh("Ba102", STANDIN_MOVE_JUMP));
  EXPECT_FALSE(StandInStartsAfresh("CS1BG", STANDIN_MOVE_SPIN));
}

UTEST(standin, a_model_falls_till_it_lands_though_crash_braces_early) {
  EXPECT_EQ(STANDIN_MOVE_FALL, StandInShownMove("Cr102", STANDIN_MOVE_IDLE, "WiC0V", 0));
  EXPECT_EQ(STANDIN_MOVE_IDLE, StandInShownMove("Cr102", STANDIN_MOVE_IDLE, "WiC0V", 1));
}

UTEST(standin, crash_standing_is_idle_even_off_the_floor) {
  ASSERT_EQ(STANDIN_MOVE_IDLE, StandInShownMove("Cr102", STANDIN_MOVE_IDLE, "WiS1V", 0));
}

UTEST(standin, a_model_with_no_fall_or_one_the_same_as_its_jump_jumps_as_it_falls) {
  EXPECT_EQ(STANDIN_MOVE_JUMP, StandInShownMove("Mo1fG", STANDIN_MOVE_FALL, "WiF1V", 0));
  EXPECT_EQ(STANDIN_MOVE_JUMP, StandInShownMove("Pin1G", STANDIN_MOVE_IDLE, "WiC0V", 0));
}

UTEST(standin, only_a_fall_of_its_own_follows_a_models_jump) {
  EXPECT_FALSE(StandInHasOwnFall("Mo1fG"));
  EXPECT_FALSE(StandInHasOwnFall("Pin1G"));
  EXPECT_TRUE(StandInHasOwnFall("Cr102"));
}

#define JUMP_FRAMES 5
#define FALL_FRAMES 15

/* the move and frame shown after some game frames of one move */
static int AirFrame(standin_clock *clock, int move, int rising, int from, int game_frames, int *shown) {
  int i;

  for (i=0;i<game_frames;i++)
    StandInClockTick(clock, move, rising, from + i, 0);
  return StandInAirFrame(clock, JUMP_FRAMES, FALL_FRAMES, 1, shown);
}

UTEST(standin, a_jump_plays_a_frame_each_game_frame_from_its_start) {
  standin_clock clock = {};
  int shown;

  EXPECT_EQ(0, AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 100, 1, &shown));
  EXPECT_EQ(4, AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 101, 4, &shown));
  EXPECT_EQ(STANDIN_MOVE_JUMP, shown);
}

UTEST(standin, a_jump_runs_on_into_the_fall_and_holds_its_last_frame) {
  standin_clock clock = {};
  int shown;

  EXPECT_EQ(0, AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 100, 6, &shown));
  EXPECT_EQ(STANDIN_MOVE_FALL, shown);
  EXPECT_EQ(14, AirFrame(&clock, STANDIN_MOVE_JUMP, 0, 106, 40, &shown));
}

UTEST(standin, a_running_jump_springs_though_crash_plays_his_fall_first) {
  standin_clock clock = {};
  int shown;

  EXPECT_EQ(3, AirFrame(&clock, STANDIN_MOVE_FALL, 1, 100, 4, &shown));
  EXPECT_EQ(STANDIN_MOVE_JUMP, shown);
  EXPECT_EQ(4, AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 104, 1, &shown));
}

UTEST(standin, walking_off_a_ledge_falls_without_a_spring) {
  standin_clock clock = {};
  int shown;

  EXPECT_EQ(0, AirFrame(&clock, STANDIN_MOVE_FALL, 0, 100, 1, &shown));
  EXPECT_EQ(STANDIN_MOVE_FALL, shown);
}

UTEST(standin, a_bounce_in_the_air_springs_from_the_start) {
  standin_clock clock = {};
  int shown;

  AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 100, 10, &shown);
  AirFrame(&clock, STANDIN_MOVE_JUMP, 0, 110, 10, &shown);
  EXPECT_EQ(0, AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 120, 1, &shown));
  EXPECT_EQ(STANDIN_MOVE_JUMP, shown);
}

UTEST(standin, a_model_with_no_fall_holds_the_end_of_its_jump) {
  standin_clock clock = {};
  int shown;

  AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 100, 30, &shown);
  EXPECT_EQ(4, StandInAirFrame(&clock, JUMP_FRAMES, 0, 1, &shown));
  EXPECT_EQ(STANDIN_MOVE_JUMP, shown);
}

UTEST(standin, a_clock_read_twice_in_a_game_frame_moves_on_once) {
  standin_clock clock = {};

  StandInClockTick(&clock, STANDIN_MOVE_SPIN, 0, 100, 0);
  StandInClockTick(&clock, STANDIN_MOVE_SPIN, 0, 101, 0);
  StandInClockTick(&clock, STANDIN_MOVE_SPIN, 0, 101, 0);
  ASSERT_EQ(1, clock.frames);
}

UTEST(standin, a_slowed_models_jump_holds_each_frame) {
  standin_clock clock = {};
  int shown;

  AirFrame(&clock, STANDIN_MOVE_JUMP, 1, 100, 8, &shown); /* 7 game frames in */
  EXPECT_EQ(3, StandInAirFrame(&clock, JUMP_FRAMES, FALL_FRAMES, 2, &shown));
  EXPECT_EQ(STANDIN_MOVE_JUMP, shown);
}

UTEST(standin, a_slowed_models_death_holds_each_frame) {
  ASSERT_EQ(3, StandInOnceFrame(7, 20, 2));
}

UTEST(standin, a_slowed_models_spin_holds_each_frame) {
  ASSERT_EQ(3, StandInSpinFrame(7, 6, 2));
}

UTEST(standin, a_slowed_spin_is_done_as_crash_spins) {
  EXPECT_EQ(13, StandInSpinFrame(16, 14, 2));
  EXPECT_EQ(0, StandInSpinFrame(17, 14, 2));
}

UTEST(standin, a_bounce_doesnt_start_a_spin_afresh) {
  standin_clock clock = {};

  StandInClockTick(&clock, STANDIN_MOVE_SPIN, 0, 100, 0);
  StandInClockTick(&clock, STANDIN_MOVE_SPIN, 1, 101, 0);
  ASSERT_EQ(1, clock.frames);
}

UTEST(standin, a_spin_as_long_as_crashs_plays_every_frame) {
  EXPECT_EQ(16, StandInSpinFrame(16, 17, 1));
  EXPECT_EQ(0, StandInSpinFrame(17, 17, 1));
}

UTEST(standin, a_spin_a_frame_longer_than_crashs_is_done_as_his_is) {
  ASSERT_EQ(0, StandInSpinFrame(17, 18, 1));
}

UTEST(standin, a_paused_models_clock_stands_still) {
  standin_clock clock = {};

  StandInClockTick(&clock, STANDIN_MOVE_SPIN, 0, 100, 0);
  StandInClockTick(&clock, STANDIN_MOVE_SPIN, 0, 101, 1);
  EXPECT_EQ(0, clock.frames);
  EXPECT_EQ(100u, clock.now);
}

UTEST(standin, a_short_spin_goes_round_and_round) {
  EXPECT_EQ(11, StandInSpinFrame(11, 12, 1));
  EXPECT_EQ(0, StandInSpinFrame(12, 12, 1));
}

UTEST(standin, a_long_spin_is_done_once_as_crash_spins) {
  EXPECT_EQ(0, StandInSpinFrame(0, 34, 1));
  EXPECT_EQ(32, StandInSpinFrame(16, 34, 1));
  EXPECT_EQ(0, StandInSpinFrame(17, 34, 1));
}

UTEST(standin, a_death_plays_once_and_holds_its_last_frame) {
  EXPECT_EQ(3, StandInOnceFrame(3, 20, 1));
  EXPECT_EQ(19, StandInOnceFrame(50, 20, 1));
}

UTEST(standin, a_frame_of_a_run_of_animations_is_found_in_the_one_it_falls_in) {
  standin_run run = { 2, { 3, 4 }, { 10, 6 }, { 1, -1 } };
  int step;

  EXPECT_EQ(12, StandInRunItem(&run, 2, &step));
  EXPECT_EQ(0, step);
  EXPECT_EQ(5, StandInRunItem(&run, 4, &step));
  EXPECT_EQ(1, step);
}

UTEST(standin, crash_2s_polar_stands_swaying_there_and_back) {
  EXPECT_STREQ("Cb9tV:42-54", StandInCharacterAnim("Cb1t2", STANDIN_MOVE_IDLE, 0));
  EXPECT_STREQ("Cb9tV:54-42", StandInCharacterAnim("Cb1t2", STANDIN_MOVE_IDLE, 1));
}

UTEST(standin, crash_2s_polar_runs) {
  ASSERT_STREQ("Cf1tV", StandInCharacterAnim("Cb1t2", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, crash_2_and_3s_crystals_float) {
  EXPECT_GT(StandInFloatHeightY("Cry12"), 0);
  EXPECT_GT(StandInFloatHeightY("Cry13"), 0);
}

UTEST(standin, crash_2_and_3s_big_models_are_shrunk_nearer_crashs_height) {
  EXPECT_EQ(28, StandInModelSize("Or1t2"));
  EXPECT_EQ(33, StandInModelSize("Goa03"));
}

UTEST(standin, crash_2_and_3s_aku_akus_float_as_crash_1s_does) {
  EXPECT_EQ(StandInFloatHeightY("WD10G"), StandInFloatHeightY("WD102"));
  EXPECT_EQ(StandInFloatHeightY("WD10G"), StandInFloatHeightY("WD103"));
}

UTEST(standin, a_model_with_no_table_has_no_animations_for_moves) {
  ASSERT_TRUE(StandInCharacterAnim("WD10G", STANDIN_MOVE_RUN, 0) == 0);
}

static int step;

UTEST(standin, koala_kong_is_drawn_smaller_than_his_own_boss_size) {
  ASSERT_EQ(55, StandInModelSize("KS1xG"));
}

UTEST(standin, mutant_n_brio_is_drawn_smaller_than_his_own_boss_size) {
  ASSERT_EQ(60, StandInModelSize("BM1rG"));
}

UTEST(standin, pinstripe_and_cortex_are_drawn_smaller_than_their_own_size) {
  ASSERT_EQ(70, StandInModelSize("Pin1G"));
  ASSERT_EQ(85, StandInModelSize("CS1BG"));
}

UTEST(standin, any_other_model_is_drawn_at_its_own_size) {
  ASSERT_EQ(100, StandInModelSize("BS1rG"));
  ASSERT_EQ(100, StandInModelSize("BD10G"));
}

UTEST(standin, the_bonus_round_cortex_is_turned_a_quarter_to_face_forward) {
  ASSERT_EQ((uint32_t)STANDIN_QUARTER_TURN, StandInModelTurn("CS1BG"));
}

UTEST(standin, any_other_model_isnt_turned) {
  ASSERT_EQ(0u, StandInModelTurn("Pin1G"));
  ASSERT_EQ(0u, StandInModelTurn("KS1xG"));
}

UTEST(standin, cortex_in_his_bonus_rounds_plays_his_rise_forward_then_back_for_every_move) {
  int move;

  for (move=0;move<STANDIN_MOVE_COUNT;move++) {
    ASSERT_STREQ("CS1BV:0-10", StandInCharacterAnim("CS1BG", move, 0));
    ASSERT_STREQ("CS1BV:10-0", StandInCharacterAnim("CS1BG", move, 1));
    ASSERT_TRUE(StandInCharacterAnim("CS1BG", move, 2) == 0);
  }
}

UTEST(standin, a_moves_animation_is_named_without_its_frames) {
  char name[STANDIN_NAME_LENGTH+1];

  StandInAnimName("CS1BV:0-20", name);
  ASSERT_STREQ("CS1BV", name);
  StandInAnimName("PiG3V", name);
  ASSERT_STREQ("PiG3V", name);
}

UTEST(standin, a_moves_animation_plays_only_the_frames_given) {
  int first;

  ASSERT_EQ(21, StandInAnimFrames("CS1BV:0-20", 24, &first, &step));
  ASSERT_EQ(0, first);
  ASSERT_EQ(1, step);
  ASSERT_EQ(5, StandInAnimFrames("CS1BV:3-7", 24, &first, &step));
  ASSERT_EQ(3, first);
}

UTEST(standin, a_moves_animation_with_no_frames_given_plays_them_all) {
  int first;

  ASSERT_EQ(24, StandInAnimFrames("CS1BV", 24, &first, &step));
  ASSERT_EQ(0, first);
  ASSERT_EQ(1, step);
}

UTEST(standin, a_moves_frames_go_no_further_than_its_animation) {
  int first;

  ASSERT_EQ(4, StandInAnimFrames("CS1BV:20-30", 24, &first, &step));
  ASSERT_EQ(20, first);
}

UTEST(standin, a_moves_frames_starting_past_its_animation_play_them_all) {
  int first;

  ASSERT_EQ(24, StandInAnimFrames("CS1BV:30-40", 24, &first, &step));
  ASSERT_EQ(0, first);
}

UTEST(standin, a_moves_frames_without_a_last_play_them_all) {
  int first;

  ASSERT_EQ(24, StandInAnimFrames("CS1BV:5", 24, &first, &step));
  ASSERT_EQ(0, first);
}

UTEST(standin, a_moves_frames_before_the_first_play_them_all) {
  int first;

  ASSERT_EQ(24, StandInAnimFrames("CS1BV:-1-3", 24, &first, &step));
  ASSERT_EQ(0, first);
}

UTEST(standin, a_moves_frames_can_run_backwards) {
  int first;

  ASSERT_EQ(11, StandInAnimFrames("CS1BV:10-0", 24, &first, &step));
  ASSERT_EQ(10, first);
  ASSERT_EQ(-1, step);
}

UTEST(standin, n_brios_idle_is_his_fights_opening) {
  static const char *idle[] = { "BP1rV", "BP2rV", "BL1rV", "BL2rV", "BL3rV" };
  int i;

  for (i=0;i<5;i++)
    ASSERT_STREQ(idle[i], StandInCharacterAnim("BS1rG", STANDIN_MOVE_IDLE, i));
  ASSERT_TRUE(StandInCharacterAnim("BS1rG", STANDIN_MOVE_IDLE, 5) == 0);
}

UTEST(standin, n_brios_other_moves_are_still) {
  int move;

  for (move=STANDIN_MOVE_IDLE+1;move<STANDIN_MOVE_COUNT;move++)
    ASSERT_TRUE(StandInCharacterAnim("BS1rG", move, 0) == 0);
}

UTEST(standin, mutant_n_brio_runs_and_stands_upright_otherwise) {
  int move;

  ASSERT_STREQ("BM7rV", StandInCharacterAnim("BM1rG", STANDIN_MOVE_RUN, 0));
  for (move=0;move<=STANDIN_MOVE_DEATH;move++) {
    if (move != STANDIN_MOVE_RUN)
      ASSERT_STREQ("BM8rV:0-0", StandInCharacterAnim("BM1rG", move, 0));
    ASSERT_TRUE(StandInCharacterAnim("BM1rG", move, 1) == 0);
  }
}

UTEST(standin, a_characters_animations_are_every_one_its_moves_name_each_once) {
  char names[STANDIN_CHARACTER_ANIMS_MAX][STANDIN_NAME_LENGTH+1];

  ASSERT_EQ(3, StandInCharacterAnims("Pin1G", names)); /* PiG3V idle and spin, PiG2V run, PiF2V the rest */
  ASSERT_STREQ("PiG3V", names[0]);
  ASSERT_STREQ("PiG2V", names[1]);
  ASSERT_STREQ("PiF2V", names[2]);
}

UTEST(standin, a_characters_animations_are_named_without_their_frames) {
  char names[STANDIN_CHARACTER_ANIMS_MAX][STANDIN_NAME_LENGTH+1];

  ASSERT_EQ(1, StandInCharacterAnims("CS1BG", names)); /* CS1BV:0-10 and CS1BV:10-0 */
  ASSERT_STREQ("CS1BV", names[0]);
}

UTEST(standin, a_model_with_no_table_has_no_animations_named) {
  char names[STANDIN_CHARACTER_ANIMS_MAX][STANDIN_NAME_LENGTH+1];

  ASSERT_EQ(0, StandInCharacterAnims("WD10G", names));
}

UTEST(standin, papu_papus_idle_is_his_fights_staff_slams_without_their_lead_in) {
  static const char *idle[] = { "ChA2V", "ChA4V", "ChA3V" };
  int i;

  for (i=0;i<3;i++)
    ASSERT_STREQ(idle[i], StandInCharacterAnim("Che1G", STANDIN_MOVE_IDLE, i));
  ASSERT_TRUE(StandInCharacterAnim("Che1G", STANDIN_MOVE_IDLE, 3) == 0);
}

UTEST(standin, papu_papu_is_drawn_at_70_percent) {
  ASSERT_EQ(70, StandInModelSize("Che1G"));
}

UTEST(standin, papu_papu_walks_and_spins_with_his_other_models_animations) {
  ASSERT_STREQ("ChI5V", StandInCharacterAnim("Che1G", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("ChH3V", StandInCharacterAnim("Che1G", STANDIN_MOVE_SPIN, 0));
  ASSERT_TRUE(StandInCharacterAnim("Che1G", STANDIN_MOVE_JUMP, 0) == 0);
  ASSERT_TRUE(StandInCharacterAnim("Che1G", STANDIN_MOVE_FALL, 0) == 0);
  ASSERT_TRUE(StandInCharacterAnim("Che1G", STANDIN_MOVE_DEATH, 0) == 0);
}

/* a mesh of triangles numbered irregularly, so that only one shift of its vertex numbers matches it */
#define STRIP_TRIS 10

static const int strip_corners[STRIP_TRIS][3] = {
  { 0, 4, 9 }, { 9, 4, 1 }, { 1, 7, 12 }, { 12, 7, 3 }, { 3, 10, 0 },
  { 0, 10, 5 }, { 5, 13, 2 }, { 2, 13, 8 }, { 8, 11, 6 }, { 6, 11, 14 }
};

static tgeo_polygon strip[STRIP_TRIS], other_strip[STRIP_TRIS];

static void Tri(tgeo_polygon *poly, int a, int b, int c) {
  memset(poly, 0, sizeof(*poly));
  poly->a_idx = a*sizeof(svtx_vertex);
  poly->b_idx = b*sizeof(svtx_vertex);
  poly->c_idx = c*sizeof(svtx_vertex);
}

static void Strip(tgeo_polygon *polys, int first) {
  int i;

  for (i=0;i<STRIP_TRIS;i++)
    Tri(&polys[i], first+strip_corners[i][0], first+strip_corners[i][1], first+strip_corners[i][2]);
}

static standin_mesh Mesh(tgeo_polygon *polys) {
  standin_mesh mesh;

  mesh.polys = polys;
  mesh.count = STRIP_TRIS;
  return mesh;
}

UTEST(standin, a_mesh_renumbered_is_found_by_the_shift_between_its_vertex_numbers) {
  int shift;

  Strip(strip, 6);
  Strip(other_strip, 0);
  ASSERT_TRUE(StandInMeshShift(Mesh(strip), Mesh(other_strip), &shift));
  ASSERT_EQ(6, shift);
  ASSERT_TRUE(StandInMeshShift(Mesh(other_strip), Mesh(strip), &shift));
  ASSERT_EQ(-6, shift);
}

UTEST(standin, a_mesh_of_no_polygons_has_no_shift) {
  standin_mesh none;
  int shift;

  Strip(other_strip, 0);
  none.polys = strip;
  none.count = 0;
  ASSERT_FALSE(StandInMeshShift(none, Mesh(other_strip), &shift));
}

UTEST(standin, a_meshs_triangles_match_whichever_corner_they_start_from) {
  int shift;

  Strip(strip, 6);
  Strip(other_strip, 0);
  Tri(&other_strip[4], 10, 0, 3);
  ASSERT_TRUE(StandInMeshShift(Mesh(strip), Mesh(other_strip), &shift));
  ASSERT_EQ(6, shift);
}

UTEST(standin, a_mesh_is_found_with_a_patch_of_its_own_in_one_triangle_of_ten) {
  int shift;

  Strip(strip, 6);
  Strip(other_strip, 0);
  Tri(&strip[9], 12, 17, 30);
  ASSERT_TRUE(StandInMeshShift(Mesh(strip), Mesh(other_strip), &shift));
  ASSERT_EQ(6, shift);
}

UTEST(standin, a_mesh_sharing_fewer_than_nine_triangles_in_ten_isnt_found) {
  int shift;

  Strip(strip, 6);
  Strip(other_strip, 0);
  Tri(&strip[8], 14, 17, 30);
  Tri(&strip[9], 12, 17, 31);
  ASSERT_FALSE(StandInMeshShift(Mesh(strip), Mesh(other_strip), &shift));
}

UTEST(standin, a_mesh_shifted_further_than_the_most_isnt_found) {
  int shift;

  Strip(strip, STANDIN_SHIFT_MAX+1);
  Strip(other_strip, 0);
  ASSERT_FALSE(StandInMeshShift(Mesh(strip), Mesh(other_strip), &shift));
}

/* frames of the meshes above: the pose, of the strip numbered from 6 (its own vertices up to 32); the frame, of
   the one numbered from 0, retargeted onto it */
#define POSE_VERTICES 33
#define RETARGET_WORDS ((sizeof(svtx_frame) + POSE_VERTICES*sizeof(svtx_vertex) + 3) / 4)

static uint32_t pose_words[RETARGET_WORDS], from_words[RETARGET_WORDS], retargeted_words[RETARGET_WORDS];
static svtx_frame *pose = reinterpret_cast<svtx_frame*>(pose_words);
static svtx_frame *from = reinterpret_cast<svtx_frame*>(from_words);
static svtx_frame *retargeted = reinterpret_cast<svtx_frame*>(retargeted_words);

static void RetargetFrames(void) {
  memset(pose_words, 0, sizeof(pose_words));
  memset(from_words, 0, sizeof(from_words));
  pose->length = POSE_VERTICES;
  pose->x = pose->y = pose->z = 128;
  from->length = 15;
  from->x = from->y = from->z = 128;
  Strip(strip, 6);
  Strip(other_strip, 0);
}

static void Place(svtx_frame *frame, int idx, uint8_t x, uint8_t y, uint8_t z) {
  frame->vertices[idx].x = x;
  frame->vertices[idx].y = y;
  frame->vertices[idx].z = z;
}

#define ASSERT_PLACED(frame, idx, X, Y, Z) do { \
  ASSERT_EQ(X, (frame)->vertices[idx].x); \
  ASSERT_EQ(Y, (frame)->vertices[idx].y); \
  ASSERT_EQ(Z, (frame)->vertices[idx].z); \
} while (0)
UTEST(standin, a_retargeted_frame_has_the_models_vertices_where_its_frame_has_theirs) {
  RetargetFrames();
  from->y = 140;
  from->bound_y2 = 50;
  Place(from, 3, 10, 20, 30);
  from->vertices[3].normal_x = 1;
  from->vertices[3].normal_y = -2;
  StandInRetargetFrame(Mesh(strip), Mesh(other_strip), 6, pose, from, retargeted);
  ASSERT_EQ((uint32_t)POSE_VERTICES, retargeted->length);
  ASSERT_EQ(140, retargeted->y);
  ASSERT_EQ(50, retargeted->bound_y2);
  ASSERT_PLACED(retargeted, 9, 10, 20, 30);
  ASSERT_EQ(1, retargeted->vertices[9].normal_x);
  ASSERT_EQ(-2, retargeted->vertices[9].normal_y);
}

UTEST(standin, a_vertex_with_no_partner_moves_as_its_nearest_partnered_vertices_do_in_the_models_own_pose) {
  RetargetFrames();
  Tri(&strip[9], 12, 17, 30);
  Place(pose, 30, 200, 200, 200);
  pose->vertices[30].normal_z = 7;
  Place(pose, 12, 210, 200, 200);
  Place(pose, 13, 190, 200, 200);
  Place(pose, 14, 200, 210, 200);
  Place(pose, 15, 200, 190, 200);
  Place(from, 6, 210, 205, 200);
  Place(from, 7, 190, 205, 200);
  Place(from, 8, 200, 215, 200);
  Place(from, 9, 200, 195, 200);
  StandInRetargetFrame(Mesh(strip), Mesh(other_strip), 6, pose, from, retargeted);
  ASSERT_PLACED(retargeted, 30, 200, 205, 200);
  ASSERT_EQ(7, retargeted->vertices[30].normal_z);
}

UTEST(standin, a_nearer_partnered_vertex_counts_more_in_where_a_vertex_with_no_partner_moves) {
  RetargetFrames();
  Tri(&strip[9], 12, 17, 30);
  Place(pose, 30, 200, 200, 200);
  Place(pose, 12, 205, 200, 200);
  Place(pose, 13, 190, 200, 200);
  Place(pose, 14, 200, 210, 200);
  Place(pose, 15, 200, 190, 200);
  Place(from, 6, 205, 220, 200); /* 5 away, 20 up */
  Place(from, 7, 190, 200, 200); /* 10 away, still */
  Place(from, 8, 200, 210, 200);
  Place(from, 9, 200, 190, 200);
  StandInRetargetFrame(Mesh(strip), Mesh(other_strip), 6, pose, from, retargeted);
  ASSERT_PLACED(retargeted, 30, 200, 211, 200); /* 20 by 1/25, against still by 3/100 */
}

UTEST(standin, ripper_roo_stretches_up_tall_walks_and_spins) {
  ASSERT_STREQ("RS1nV", StandInCharacterAnim("RS1nG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("RS2nV", StandInCharacterAnim("RS1nG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("RS3nV", StandInCharacterAnim("RS1nG", STANDIN_MOVE_SPIN, 0));
  ASSERT_TRUE(StandInCharacterAnim("RS1nG", STANDIN_MOVE_JUMP, 0) == 0);
  ASSERT_TRUE(StandInCharacterAnim("RS1nG", STANDIN_MOVE_FALL, 0) == 0);
  ASSERT_TRUE(StandInCharacterAnim("RS1nG", STANDIN_MOVE_DEATH, 0) == 0);
}

static uint32_t standing_words[(sizeof(svtx_frame) + 2*sizeof(svtx_vertex) + 3) / 4];
static svtx_frame *standing = reinterpret_cast<svtx_frame*>(standing_words);
UTEST(standin, a_frame_that_would_go_below_the_standing_poses_feet_is_lifted_onto_them) {
  TwoVertexFrame(standing, 138, 20, 90); /* feet at 30 */
  TwoVertexFrame(stand_in_frame, 128, 10, 90); /* lowest at 10 */
  ASSERT_EQ(128 + 20, StandInAboveFloorY(stand_in_frame, standing));
}

UTEST(standin, a_frame_above_the_standing_poses_feet_stays_where_it_is) {
  TwoVertexFrame(standing, 138, 20, 90);
  TwoVertexFrame(stand_in_frame, 128, 40, 90);
  ASSERT_EQ(128, StandInAboveFloorY(stand_in_frame, standing));
}

UTEST(standin, a_low_leap_is_a_quarter_as_far_above_the_standing_poses_feet) {
  TwoVertexFrame(standing, 138, 20, 90); /* feet at 30 */
  TwoVertexFrame(stand_in_frame, 158, 40, 90); /* lowest at 70 */
  ASSERT_EQ(158 - 30, StandInLowLeapY(stand_in_frame, standing));
}

UTEST(standin, a_low_leap_that_would_go_below_the_standing_poses_feet_is_lifted_onto_them) {
  TwoVertexFrame(standing, 138, 20, 90);
  TwoVertexFrame(stand_in_frame, 128, 10, 90);
  ASSERT_EQ(128 + 20, StandInLowLeapY(stand_in_frame, standing));
}

UTEST(standin, ripper_roo_is_kept_above_the_floor_as_his_idle_stretches_his_feet_down) {
  ASSERT_TRUE(StandInKeptAboveFloor("RS1nG"));
}

UTEST(standin, a_character_whose_arms_swing_below_its_feet_isnt_kept_above_the_floor) {
  ASSERT_FALSE(StandInKeptAboveFloor("KS1xG"));
}

UTEST(standin, ripper_roo_is_drawn_at_70_percent) {
  ASSERT_EQ(70, StandInModelSize("RS1nG"));
}

/* a model to walk, facing the way crash does (along z): a body up high (vertices 0-2); two legs from the knee down
   (3-5, 6-8), pieces of their own, each with its knee at 60 and its toe 20 below on the floor at 40, under its knee
   or a step ahead; and its hips (9-11) above them, a waist at 90, above its hips (at 80, a shin's length above the
   knees), and the top of a thigh at 76, just below its hip, over the first leg's knee */
#define WALKER_VERTICES 12
#define WALKER_WORDS ((sizeof(svtx_frame) + WALKER_VERTICES*sizeof(svtx_vertex) + 3) / 4)

static tgeo_polygon walker_polys[4];
static uint32_t walker_words[WALKER_WORDS], walked_words[WALKER_WORDS];
static svtx_frame *walker = reinterpret_cast<svtx_frame*>(walker_words);
static svtx_frame *walked = reinterpret_cast<svtx_frame*>(walked_words);

static standin_mesh Walker(int legs, int step_ahead) {
  standin_mesh mesh;

  memset(walker_words, 0, sizeof(walker_words));
  walker->length = WALKER_VERTICES;
  walker->x = walker->y = walker->z = 128;
  Place(walker, 0, 100, 100, 100); Place(walker, 1, 110, 100, 100); Place(walker, 2, 105, 110, 100);
  Place(walker, 3, 90, 60, 100); Place(walker, 4, 92, 60, 100); Place(walker, 5, 91, 40, 100 + step_ahead);
  Place(walker, 6, 110, 60, 100); Place(walker, 7, 112, 60, 100); Place(walker, 8, 111, 40, 100);
  Place(walker, 9, 100, 90, 100); Place(walker, 10, 91, 76, 100); Place(walker, 11, 111, 90, 100);
  Tri(&walker_polys[0], 0, 1, 2);
  Tri(&walker_polys[1], 3, 4, 5);
  Tri(&walker_polys[2], 6, 7, 8);
  Tri(&walker_polys[3], 9, 10, 11);
  if (!legs)
    Tri(&walker_polys[2], 2, 5, 8); /* one piece, joined to the body */
  mesh.polys = walker_polys;
  mesh.count = 4;
  return mesh;
}

static standin_mesh WalkerMesh(void) {
  standin_mesh mesh;

  mesh.polys = walker_polys;
  mesh.count = 4;
  return mesh;
}

static int32_t AbsoluteX(svtx_frame *frame, int idx) { return frame->x - 128 + frame->vertices[idx].x; }
static int32_t AbsoluteY(svtx_frame *frame, int idx) { return frame->y - 128 + frame->vertices[idx].y; }
static int32_t AbsoluteZ(svtx_frame *frame, int idx) { return frame->z - 128 + frame->vertices[idx].z; }
UTEST(standin, a_quarter_through_a_built_walk_one_whole_leg_swings_forward_from_its_hip_and_the_other_back) {
  ASSERT_TRUE(StandInWalkFrame(Walker(1, 0), walker, STANDIN_WALK_STEPS/4, walked));
  ASSERT_EQ(120, AbsoluteZ(walked, 5)); /* 40 below its hip, swung 30 degrees: 20 ahead */
  ASSERT_EQ(80, AbsoluteZ(walked, 8));
  ASSERT_EQ(91, AbsoluteX(walked, 5)); /* not out to the side */
}

UTEST(standin, a_thigh_swings_whole_with_its_leg_right_up_to_its_hip) {
  ASSERT_TRUE(StandInWalkFrame(Walker(1, 0), walker, STANDIN_WALK_STEPS/4, walked));
  ASSERT_EQ(102, AbsoluteZ(walked, 10)); /* 4 below its hip, swung the leg's 30 degrees: 2 ahead */
}

UTEST(standin, the_hips_above_the_legs_stay_as_they_swing) {
  ASSERT_TRUE(StandInWalkFrame(Walker(1, 0), walker, STANDIN_WALK_STEPS/4, walked));
  ASSERT_EQ(100, AbsoluteZ(walked, 9));
  ASSERT_EQ(100, AbsoluteZ(walked, 11));
}

UTEST(standin, a_leg_coming_forward_bends_at_the_knee) {
  ASSERT_TRUE(StandInWalkFrame(Walker(1, 0), walker, 0, walked));
  ASSERT_EQ(100, AbsoluteZ(walked, 3)); /* its knee, under its hip */
  ASSERT_TRUE(AbsoluteZ(walked, 5) < 100); /* its foot back */
  ASSERT_EQ(100, AbsoluteZ(walked, 8)); /* the other leg straight */
}

UTEST(standin, a_built_walk_keeps_a_foot_on_the_floor_so_its_body_bobs_as_its_legs_swing) {
  ASSERT_TRUE(StandInWalkFrame(Walker(1, 0), walker, STANDIN_WALK_STEPS/4, walked));
  ASSERT_EQ(40, AbsoluteY(walked, 5));
  ASSERT_EQ(95, AbsoluteY(walked, 0)); /* the feet swung up 40 - 40 cos 30, 5 */
}

UTEST(standin, a_leg_standing_a_step_ahead_is_brought_under_its_hip_before_it_walks) {
  ASSERT_TRUE(StandInWalkFrame(Walker(1, 8), walker, STANDIN_WALK_STEPS/2, walked)); /* its swing back to the middle */
  ASSERT_EQ(100, AbsoluteZ(walked, 5));
}

UTEST(standin, a_model_without_two_pieces_on_the_floor_builds_no_walk) {
  ASSERT_FALSE(StandInWalkFrame(Walker(0, 0), walker, 0, walked));
}

UTEST(standin, tawna_stands_in_her_most_upright_pose_and_walks_with_a_walk_built_from_it) {
  ASSERT_STREQ("Ta1BV:12-12", StandInCharacterAnim("Ta1BG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("TaWkV", StandInCharacterAnim("Ta1BG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("Ta1BV:12-12", StandInBuiltWalkPose("TaWkV"));
}

UTEST(standin, an_animation_from_the_games_files_isnt_built) {
  ASSERT_TRUE(StandInBuiltWalkPose("ChI5V") == 0);
}

UTEST(standin, tawna_is_turned_three_quarters_to_face_the_way_crash_does) {
  ASSERT_EQ((uint32_t)3*STANDIN_QUARTER_TURN, StandInModelTurn("Ta1BG"));
}

UTEST(standin, tawna_is_drawn_at_80_percent) {
  ASSERT_EQ(80, StandInModelSize("Ta1BG"));
}

UTEST(standin, a_leg_standing_across_the_other_is_brought_under_its_own_side_before_it_walks) {
  Walker(1, 0);
  Place(walker, 5, 105, 40, 100); /* the first leg's toe across, nearly under the other's */
  ASSERT_TRUE(StandInWalkFrame(WalkerMesh(), walker, STANDIN_WALK_STEPS/2, walked));
  ASSERT_EQ(91, AbsoluteX(walked, 5)); /* under its hip, the hips 20 apart */
}

UTEST(standin, legs_whose_hips_are_one_ahead_of_the_other_are_both_brought_under_the_hips_middle) {
  Walker(1, 0);
  Place(walker, 10, 91, 76, 108); /* the first leg's thigh, so its hip, 8 ahead */
  ASSERT_TRUE(StandInWalkFrame(WalkerMesh(), walker, STANDIN_WALK_STEPS/2, walked));
  ASSERT_EQ(104, AbsoluteZ(walked, 5));
}

/* a model to walk whose feet (3-5, 6-8) are pieces of their own, from 46 down to their toes on the floor at 40, and
   whose legs (9-14) are one piece, from 50 up, joined at a crotch at 80 (15); its body (0-2) up high */
#define FOOTED_WALKER_VERTICES 16
#define FOOTED_WALKER_WORDS ((sizeof(svtx_frame) + FOOTED_WALKER_VERTICES*sizeof(svtx_vertex) + 3) / 4)

static tgeo_polygon footed_walker_polys[6];
static uint32_t footed_walker_words[FOOTED_WALKER_WORDS], footed_walked_words[FOOTED_WALKER_WORDS];
static svtx_frame *footed_walker = reinterpret_cast<svtx_frame*>(footed_walker_words);
static svtx_frame *footed_walked = reinterpret_cast<svtx_frame*>(footed_walked_words);

static standin_mesh FootedWalker(void) {
  standin_mesh mesh;

  memset(footed_walker_words, 0, sizeof(footed_walker_words));
  footed_walker->length = FOOTED_WALKER_VERTICES;
  footed_walker->x = footed_walker->y = footed_walker->z = 128;
  Place(footed_walker, 0, 100, 100, 100); Place(footed_walker, 1, 110, 100, 100);
  Place(footed_walker, 2, 105, 110, 100);
  Place(footed_walker, 3, 90, 46, 100); Place(footed_walker, 4, 92, 46, 100); Place(footed_walker, 5, 91, 40, 100);
  Place(footed_walker, 6, 110, 46, 100); Place(footed_walker, 7, 112, 46, 100); Place(footed_walker, 8, 111, 40, 100);
  Place(footed_walker, 9, 90, 50, 100); Place(footed_walker, 10, 92, 50, 100); Place(footed_walker, 11, 91, 70, 100);
  Place(footed_walker, 12, 110, 50, 100); Place(footed_walker, 13, 112, 50, 100);
  Place(footed_walker, 14, 111, 70, 100);
  Place(footed_walker, 15, 101, 80, 100);
  Tri(&footed_walker_polys[0], 0, 1, 2);
  Tri(&footed_walker_polys[1], 3, 4, 5);
  Tri(&footed_walker_polys[2], 6, 7, 8);
  Tri(&footed_walker_polys[3], 9, 10, 11);
  Tri(&footed_walker_polys[4], 12, 13, 14);
  Tri(&footed_walker_polys[5], 11, 14, 15);
  mesh.polys = footed_walker_polys;
  mesh.count = 6;
  return mesh;
}

UTEST(standin, a_built_walks_legs_swing_from_no_lower_than_where_its_thighs_join) {
  ASSERT_TRUE(StandInWalkFrame(FootedWalker(), footed_walker, STANDIN_WALK_STEPS/4, footed_walked));
  ASSERT_EQ(120, AbsoluteZ(footed_walked, 5)); /* 40 below the crotch, swung 30 degrees: 20 ahead */
}

UTEST(standin, tawna_and_crash_stand_still_and_his_legs_walk_with_a_walk_built_from_the_pose) {
  ASSERT_STREQ("Ta1VV:0-0", StandInCharacterAnim("Ta1VG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("TcWkV", StandInCharacterAnim("Ta1VG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("Ta1VV:0-0", StandInBuiltWalkPose("TcWkV"));
  ASSERT_TRUE(StandInCharacterAnim("Ta1VG", STANDIN_MOVE_SPIN, 0) == 0);
}

UTEST(standin, tawna_and_crash_are_turned_three_quarters_to_face_the_way_crash_does) {
  ASSERT_EQ((uint32_t)3*STANDIN_QUARTER_TURN, StandInModelTurn("Ta1VG"));
}

UTEST(standin, tawna_and_crash_are_drawn_at_65_percent_so_crash_is_his_own_size) {
  ASSERT_EQ(65, StandInModelSize("Ta1VG"));
}

UTEST(standin, the_shield_native_walks_behind_his_shield_and_swings_it_aside_to_spin) {
  ASSERT_STREQ("Na1iV:0-0", StandInCharacterAnim("Na1iG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Na1iV", StandInCharacterAnim("Na1iG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("Na2iV", StandInCharacterAnim("Na1iG", STANDIN_MOVE_SPIN, 0));
  ASSERT_TRUE(StandInCharacterAnim("Na1iG", STANDIN_MOVE_JUMP, 0) == 0);
}

UTEST(standin, the_shield_native_is_kept_above_the_floor_as_his_walk_dips) {
  ASSERT_TRUE(StandInKeptAboveFloor("Na1iG"));
}

UTEST(standin, the_shield_native_is_drawn_at_90_percent) {
  ASSERT_EQ(90, StandInModelSize("Na1iG"));
}

UTEST(standin, the_spit_roast_hog_turns_standing_and_running) {
  ASSERT_STREQ("NS1hV", StandInCharacterAnim("NS1hG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("NS2hV", StandInCharacterAnim("NS1hG", STANDIN_MOVE_IDLE, 1));
  ASSERT_STREQ("NS1hV", StandInCharacterAnim("NS1hG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("NS2hV", StandInCharacterAnim("NS1hG", STANDIN_MOVE_RUN, 1));
}

UTEST(standin, the_spit_roast_hog_is_drawn_at_50_percent) {
  ASSERT_EQ(50, StandInModelSize("NS1hG"));
}

UTEST(standin, the_lab_assistant_stands_still_on_both_feet) {
  ASSERT_STREQ("LW3FV:1-1", StandInCharacterAnim("Ls1FG", STANDIN_MOVE_IDLE, 0));
}

UTEST(standin, the_lab_assistant_walks_and_looks_around_to_spin) {
  ASSERT_STREQ("LW1FV", StandInCharacterAnim("Ls1FG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("LW2FV", StandInCharacterAnim("Ls1FG", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, the_lab_assistant_is_drawn_at_80_percent) {
  ASSERT_EQ(80, StandInModelSize("Ls1FG"));
}

UTEST(standin, stormy_ascents_lab_assistant_juggles_test_tubes_and_throws_one_to_spin) {
  ASSERT_STREQ("LW2EV", StandInCharacterAnim("LW1EG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("LW2EV", StandInCharacterAnim("LW1EG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("LW1EV", StandInCharacterAnim("LW1EG", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, stormy_ascents_lab_assistant_is_drawn_at_80_percent) {
  ASSERT_EQ(80, StandInModelSize("LW1EG"));
}

UTEST(standin, the_toxic_waste_worker_holds_a_barrel_in_front_of_him_still_whatever_crash_does) {
  int move;

  for (move=STANDIN_MOVE_IDLE;move<=STANDIN_MOVE_DEATH;move++)
    ASSERT_STREQ("FaS2V:15-15", StandInCharacterAnim("Fat1G", move, 0));
}

UTEST(standin, the_toxic_waste_worker_is_drawn_at_70_percent) {
  ASSERT_EQ(70, StandInModelSize("Fat1G"));
}

UTEST(standin, the_gunman_twirls_his_guns_and_raises_them_to_spin) {
  ASSERT_STREQ("SliSV", StandInCharacterAnim("SlimG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("SliSV", StandInCharacterAnim("SlimG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("SliLV", StandInCharacterAnim("SlimG", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, the_gunman_is_kept_above_the_floor_as_raising_his_guns_sits_him_lower) {
  ASSERT_TRUE(StandInKeptAboveFloor("SlimG"));
}

UTEST(standin, the_gunman_is_drawn_at_80_percent) {
  ASSERT_EQ(80, StandInModelSize("SlimG"));
}

UTEST(standin, the_crab_scuttles_and_raises_its_claws_to_spin) {
  ASSERT_STREQ("Cr19V", StandInCharacterAnim("Cr19G", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Cr19V", StandInCharacterAnim("Cr19G", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("Cr29V:0-0", StandInCharacterAnim("Cr19G", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, the_crab_is_kept_above_the_floor_as_raising_its_claws_sits_it_lower) {
  ASSERT_TRUE(StandInKeptAboveFloor("Cr19G"));
}

UTEST(standin, the_turtle_walks_pulls_into_its_shell_to_jump_pushes_out_its_spikes_to_spin_and_flips_over_to_die) {
  ASSERT_STREQ("Tu19V", StandInCharacterAnim("Tu19G", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Tu19V", StandInCharacterAnim("Tu19G", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("Tu29V:3-3", StandInCharacterAnim("Tu19G", STANDIN_MOVE_JUMP, 0)); /* pulled into its shell */
  ASSERT_STREQ("Tu29V:3-3", StandInCharacterAnim("Tu19G", STANDIN_MOVE_FALL, 0));
  ASSERT_STREQ("Tu29V", StandInCharacterAnim("Tu19G", STANDIN_MOVE_SPIN, 0));
  ASSERT_STREQ("Tu59V", StandInCharacterAnim("Tu19G", STANDIN_MOVE_DEATH, 0));
}

UTEST(standin, the_turtle_is_kept_above_the_floor_as_its_flip_dips_lower) {
  ASSERT_TRUE(StandInKeptAboveFloor("Tu19G"));
}

UTEST(standin, the_monkey_knuckles_about_hops_to_jump_and_flings_its_arms_out_to_spin) {
  ASSERT_STREQ("Mo2fV", StandInCharacterAnim("Mo1fG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Mo2fV", StandInCharacterAnim("Mo1fG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("Mo1fV", StandInCharacterAnim("Mo1fG", STANDIN_MOVE_JUMP, 0));
  ASSERT_STREQ("Mo3fV", StandInCharacterAnim("Mo1fG", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, the_monkey_is_kept_above_the_floor_as_its_hop_dips_lower) {
  ASSERT_TRUE(StandInKeptAboveFloor("Mo1fG"));
}

UTEST(standin, the_warthog_gallops_and_rears_up_to_spin) {
  ASSERT_STREQ("WarRV:0-0", StandInCharacterAnim("WartG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("WarRV", StandInCharacterAnim("WartG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("WarHV", StandInCharacterAnim("WartG", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, the_lizard_crouches_scuttles_on_the_ground_and_leaps_to_jump) {
  ASSERT_STREQ("LizgV:0-0", StandInCharacterAnim("LizgG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("LizgV:40-52", StandInCharacterAnim("LizgG", STANDIN_MOVE_RUN, 0)); /* its leap's frames on the ground */
  ASSERT_STREQ("LizgV:0-8", StandInCharacterAnim("LizgG", STANDIN_MOVE_RUN, 1));
  ASSERT_STREQ("LizgV:8-0", StandInCharacterAnim("LizgG", STANDIN_MOVE_RUN, 2));
  ASSERT_STREQ("LizgV:52-40", StandInCharacterAnim("LizgG", STANDIN_MOVE_RUN, 3));
  ASSERT_STREQ("LizgV:10-30", StandInCharacterAnim("LizgG", STANDIN_MOVE_JUMP, 0));
}

UTEST(standin, the_spider_wiggles_its_legs_standing_and_walking) {
  ASSERT_STREQ("Sp1sV", StandInCharacterAnim("Sp1sG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Sp1sV", StandInCharacterAnim("Sp1sG", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, the_venus_flytrap_sways_and_lunges_to_bite_to_spin) {
  ASSERT_STREQ("JuPcV", StandInCharacterAnim("JuPcG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("JuPcV", StandInCharacterAnim("JuPcG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("JupcV", StandInCharacterAnim("JuPcG", STANDIN_MOVE_SPIN, 0));
}

UTEST(standin, the_butterfly_flaps_standing_and_flying_along) {
  ASSERT_STREQ("JuB9V", StandInCharacterAnim("JuB9G", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("JuB9V", StandInCharacterAnim("JuB9G", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, the_butterfly_isnt_kept_above_the_floor) {
  ASSERT_FALSE(StandInKeptAboveFloor("JuB9G")); /* it floats clear of the floor */
}

UTEST(standin, the_butterfly_is_drawn_at_300_percent) {
  ASSERT_EQ(300, StandInModelSize("JuB9G"));
}

UTEST(standin, the_bats_flap_standing_and_flying_along) {
  ASSERT_STREQ("Ba1sV", StandInCharacterAnim("Ba1sG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Ba1sV", StandInCharacterAnim("Ba1sG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("Ba1wV", StandInCharacterAnim("Ba1wG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Ba1wV", StandInCharacterAnim("Ba1wG", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, the_bats_arent_kept_above_the_floor) {
  ASSERT_FALSE(StandInKeptAboveFloor("Ba1sG")); /* they float clear of the floor */
  ASSERT_FALSE(StandInKeptAboveFloor("Ba1wG"));
}

UTEST(standin, the_iguana_walks_standing_and_running) {
  ASSERT_STREQ("Ig1wV", StandInCharacterAnim("Ig1wG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Ig1wV", StandInCharacterAnim("Ig1wG", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, the_robots_play_their_loops_standing_and_moving) {
  ASSERT_STREQ("PREAV", StandInCharacterAnim("PRE1G", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("PREAV", StandInCharacterAnim("PRE1G", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("PRSSV", StandInCharacterAnim("PRS1G", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("PRSSV", StandInCharacterAnim("PRS1G", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, the_river_plant_sways_open_and_snaps_shut_to_spin) {
  ASSERT_STREQ("RV1fV", StandInCharacterAnim("RV1fG", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("RV1fV", StandInCharacterAnim("RV1fG", STANDIN_MOVE_RUN, 0));
  ASSERT_STREQ("RV2fV", StandInCharacterAnim("RV1fG", STANDIN_MOVE_SPIN, 0));
  ASSERT_STREQ("RV4fV", StandInCharacterAnim("RV1fG", STANDIN_MOVE_SPIN, 1));
}

UTEST(standin, the_bounce_arrow_and_iron_switch_crates_loop_their_animation_whatever_crash_does) {
  static const char *crates[][2] = {
    { "BF10G", "BF10V" }, { "BS10G", "BS10V" }, { "BA10G", "BA10V" }
  };
  int i, move;

  for (i=0;i<3;i++) {
    for (move=0;move<STANDIN_MOVE_COUNT;move++)
      ASSERT_STREQ(crates[i][1], StandInCharacterAnim(crates[i][0], move, 0));
  }
}

UTEST(standin, the_checkpoint_crate_has_no_animations_for_moves) {
  int move;

  for (move=0;move<STANDIN_MOVE_COUNT;move++)
    ASSERT_TRUE(StandInCharacterAnim("BC10G", move, 0) == 0);
}

UTEST(standin, aku_aku_floats_55_percent_of_crashs_height_above_the_floor) {
  ASSERT_EQ(179, StandInFloatY("WD10G", 2400)); /* 163 * 4800 * 55% in his units, at a scale of 2400 */
}

UTEST(standin, a_character_on_its_feet_doesnt_float) {
  ASSERT_EQ(0, StandInFloatY("Che1G", 2400));
}

UTEST(standin, the_butterfly_floats_60_percent_of_crashs_height_above_the_floor) {
  ASSERT_EQ(196, StandInFloatY("JuB9G", 2400));
}

UTEST(standin, the_bats_float_40_percent_of_crashs_height_above_the_floor) {
  ASSERT_EQ(130, StandInFloatY("Ba1sG", 2400));
  ASSERT_EQ(130, StandInFloatY("Ba1wG", 2400));
}

UTEST(standin, the_gems_and_key_float_40_percent_of_crashs_height_above_the_floor) {
  const char *pickups[] = { "Gc10G", "Ge10G", "Ge20G", "Ge30G", "Ge40G", "Ge50G", "Ge60G", "Gk10G" };
  size_t i;

  for (i=0;i<sizeof(pickups)/sizeof(pickups[0]);i++)
    ASSERT_EQ(130, StandInFloatY(pickups[i], 2400));
}

UTEST(standin, the_fruit_and_tokens_float_60_percent_of_crashs_height_above_the_floor) {
  ASSERT_EQ(117360, StandInFloatHeightY("FruiC")); /* 163 * 4800 * 60% / 4 world units */
}

UTEST(standin, a_sprite_on_the_floor_doesnt_float) {
  ASSERT_EQ(0, StandInFloatHeightY("BoxsC"));
}

UTEST(standin, a_sprite_faces_the_camera_whichever_way_crash_faces) {
  ASSERT_EQ(0u, StandInSpriteTurn(STANDIN_MOVE_IDLE, 5));
  ASSERT_EQ(0u, StandInSpriteTurn(STANDIN_MOVE_RUN, 5));
  ASSERT_EQ(0u, StandInSpriteTurn(STANDIN_MOVE_JUMP, 5));
}

UTEST(standin, a_sprite_turns_once_round_over_crashs_17_frame_spin) {
  ASSERT_EQ(0u, StandInSpriteTurn(STANDIN_MOVE_SPIN, 0));
  ASSERT_EQ(0x1000u * 8 / 17, StandInSpriteTurn(STANDIN_MOVE_SPIN, 8));
  ASSERT_EQ(0x1000u * 16 / 17, StandInSpriteTurn(STANDIN_MOVE_SPIN, 16));
  ASSERT_EQ(0u, StandInSpriteTurn(STANDIN_MOVE_SPIN, 17));
}

UTEST(standin, the_spiked_robot_floats_50_percent_of_crashs_height_above_the_floor) {
  ASSERT_EQ(122, StandInFloatY("PRE1G", 3200));
}

UTEST(standin, the_spiked_robot_bobs_8_percent_of_crashs_height_up_and_down) {
  ASSERT_EQ(0, StandInBobY("PRE1G", 0, 0));
  ASSERT_EQ(15648, StandInBobY("PRE1G", STANDIN_BOB_FRAMES/4, 0)); /* 163 * 4800 * 8% / 4 world units */
  ASSERT_EQ(-15648, StandInBobY("PRE1G", 3*STANDIN_BOB_FRAMES/4, 0));
}

UTEST(standin, a_model_that_doesnt_bob_keeps_still) {
  ASSERT_EQ(0, StandInBobY("Che1G", STANDIN_BOB_FRAMES/4, 0));
}

UTEST(standin, aku_aku_bobs_up_and_down_as_the_spiked_robot_does) {
  ASSERT_EQ(StandInBobY("PRE1G", STANDIN_BOB_FRAMES/4, 0), StandInBobY("WD10G", STANDIN_BOB_FRAMES/4, 0));
  ASSERT_EQ(StandInBobY("PRE1G", 3*STANDIN_BOB_FRAMES/4, 0), StandInBobY("WD10G", 3*STANDIN_BOB_FRAMES/4, 0));
}

UTEST(standin, the_spit_roast_hog_is_centred_over_crash_by_its_standing_pose) {
  int32_t dx, dz;

  Walker(1, 0); /* x 90 to 112, z 100 */
  ASSERT_TRUE(StandInCentreShift("NS1hG", walker, &dx, &dz));
  ASSERT_EQ(-101, dx);
  ASSERT_EQ(-100, dz);
}

UTEST(standin, crash_3s_cobra_and_vase_carrier_are_centred_over_crash) {
  int32_t dx, dz;

  Walker(1, 0);
  EXPECT_TRUE(StandInCentreShift("CbrA3", walker, &dx, &dz));
  EXPECT_TRUE(StandInCentreShift("VA1m3", walker, &dx, &dz));
}

UTEST(standin, crash_3s_cobra_sways_there_and_back_whether_it_stands_or_runs) {
  EXPECT_STREQ("Cb1AV:36-48", StandInCharacterAnim("CbrA3", STANDIN_MOVE_IDLE, 0));
  EXPECT_STREQ("Cb1AV:48-36", StandInCharacterAnim("CbrA3", STANDIN_MOVE_IDLE, 1));
  EXPECT_STREQ("Cb1AV:36-48", StandInCharacterAnim("CbrA3", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, crash_3s_cobra_is_turned_half_way_round_to_face_forward) {
  ASSERT_EQ((uint32_t)2*STANDIN_QUARTER_TURN, StandInModelTurn("CbrA3"));
}

UTEST(standin, crash_3s_crocodile_is_turned_a_quarter_to_face_forward) {
  ASSERT_EQ((uint32_t)STANDIN_QUARTER_TURN, StandInModelTurn("CroA3"));
}

UTEST(standin, a_model_not_listed_keeps_its_own_middle) {
  int32_t dx, dz;

  Walker(1, 0);
  ASSERT_FALSE(StandInCentreShift("Che1G", walker, &dx, &dz));
}

UTEST(standin, koala_kong_is_sunk_10_percent_of_crashs_height_to_stand_on_the_floor) {
  ASSERT_EQ(-33, StandInFloatY("KS1xG", 2400)); /* his feet stopped above crash's shadow */
}

UTEST(standin, the_dog_is_drawn_at_40_percent) {
  ASSERT_EQ(40, StandInModelSize("GD15G"));
}

UTEST(standin, the_tnt_crate_counts_down_whatever_crash_does) {
  static const char *countdown[] = { "BT10V", "BT40V", "BT30V", "BT20V" }; /* 3, 2, 1 */
  int move, step;

  for (move=0;move<STANDIN_MOVE_COUNT;move++) {
    for (step=0;step<4;step++)
      ASSERT_STREQ(countdown[step], StandInCharacterAnim("BT10G", move, step));
  }
}

UTEST(standin, the_tnt_crate_counts_a_number_a_second_as_in_the_game) {
  ASSERT_EQ(30, StandInModelPace("BT10G"));
}

UTEST(standin, a_model_plays_a_frame_each_game_frame) {
  ASSERT_EQ(1, StandInModelPace("Che1G"));
}

UTEST(standin, the_tnt_crates_numbers_are_drawn_with_their_own_models_for_their_textures) {
  ASSERT_TRUE(StandInDrawnWithOwnModel("BT20G"));
  ASSERT_TRUE(StandInDrawnWithOwnModel("BT30G"));
  ASSERT_TRUE(StandInDrawnWithOwnModel("BT40G"));
}

UTEST(standin, a_model_of_the_chosen_ones_mesh_is_retargeted_onto_it) {
  ASSERT_FALSE(StandInDrawnWithOwnModel("ChI5G"));
}

UTEST(standin, the_butterfly_flaps_at_half_speed) {
  ASSERT_EQ(2, StandInModelPace("JuB9G"));
}

UTEST(standin, the_camera_robot_plays_its_animation_standing_and_moving) {
  ASSERT_STREQ("Psr5V", StandInCharacterAnim("Psr5G", STANDIN_MOVE_IDLE, 0));
  ASSERT_STREQ("Psr5V", StandInCharacterAnim("Psr5G", STANDIN_MOVE_RUN, 0));
}

UTEST(standin, the_camera_robot_turns_round_about_once_a_second) {
  standin_spin spin;

  spin = StandInSpin("Psr5G", STANDIN_SPIN_FRAMES/4, 0);
  ASSERT_EQ(0x400, spin.round); /* a quarter turn */
  ASSERT_EQ(0, StandInSpin("Psr5G", STANDIN_SPIN_FRAMES, 0).round);
}

UTEST(standin, the_camera_robot_tumbles_end_over_end_as_it_turns_round) {
  ASSERT_EQ(0x400, StandInSpin("Psr5G", STANDIN_TUMBLE_FRAMES/4, 0).over);
  ASSERT_EQ(0, StandInSpin("Psr5G", STANDIN_TUMBLE_FRAMES, 0).over);
}

UTEST(standin, the_camera_robot_rolls_too_as_it_turns_and_tumbles) {
  ASSERT_EQ(0x400, StandInSpin("Psr5G", STANDIN_ROLL_FRAMES/4, 0).roll);
  ASSERT_EQ(0, StandInSpin("Psr5G", STANDIN_ROLL_FRAMES, 0).roll);
}

UTEST(standin, a_model_that_doesnt_spin_faces_the_way_crash_does) {
  standin_spin spin;

  spin = StandInSpin("PRE1G", STANDIN_SPIN_FRAMES/4, 0);
  ASSERT_EQ(0, spin.round);
  ASSERT_EQ(0, spin.over);
  ASSERT_EQ(0, spin.roll);
}

UTEST(standin, a_spinning_model_turns_about_its_standing_poses_middle) {
  Walker(1, 0); /* y 40 to 110 */
  ASSERT_EQ(75, StandInMiddleY(walker));
}

UTEST(standin, a_spinning_model_is_lifted_half_its_height_and_30_percent_of_crashs_above_the_floor) {
  ASSERT_EQ(35*2400/STANDIN_WORLD_UNIT + 58680, StandInSpinLiftY(35, 2400)); /* 163 * 4800 * 30% / 4 world units */
}

#define HALF_CRASHS_SCALE 2400

UTEST(standin, a_poses_height_is_its_lowest_to_highest_point_at_its_scale_in_world_units) {
  TwoVertexFrame(stand_in_frame, 128, 10, 90);
  ASSERT_EQ((90 - 10)*HALF_CRASHS_SCALE/STANDIN_WORLD_UNIT, StandInHeightY(stand_in_frame, HALF_CRASHS_SCALE));
}

#define MAP_CRASH_SCALE 0x4CC

UTEST(standin, a_lift_at_an_objects_own_size_is_as_it_is) {
  ASSERT_EQ(STANDIN_CRASH_HEIGHT_Y, StandInAtScale(STANDIN_CRASH_HEIGHT_Y, STANDIN_OBJECT_SCALE));
}

#define CRASHS_HEIGHT_AT_MAP_SCALE 58641

UTEST(standin, a_lift_shrinks_with_a_smaller_object_rounding_down) {
  ASSERT_EQ(CRASHS_HEIGHT_AT_MAP_SCALE, StandInAtScale(STANDIN_CRASH_HEIGHT_Y, MAP_CRASH_SCALE));
}

UTEST(standin, a_flipped_objects_lift_goes_by_its_size) {
  ASSERT_EQ(CRASHS_HEIGHT_AT_MAP_SCALE, StandInAtScale(STANDIN_CRASH_HEIGHT_Y, -MAP_CRASH_SCALE));
}

#define HEAD_Y 60
#define HAND_Y 90
#define AT_REACH     (STANDIN_SEAT_REACH*STANDIN_WORLD_UNIT/HALF_CRASHS_SCALE)
#define BEYOND_REACH (AT_REACH + 1)

/* a head, and a hand raised above it, each that far from the middle: to the side and to the front */
static void HeadAndHandFrame(int head_x, int head_z, int hand_x, int hand_z) {
  TwoVertexFrame(stand_in_frame, 128, HEAD_Y, HAND_Y);
  stand_in_frame->x = 128 + std::min({0, head_x, hand_x});
  stand_in_frame->z = 128 + std::min({0, head_z, hand_z});
  stand_in_frame->vertices[0].x = 128 + hand_x - stand_in_frame->x;
  stand_in_frame->vertices[0].z = 128 + hand_z - stand_in_frame->z;
  stand_in_frame->vertices[1].x = 128 + head_x - stand_in_frame->x;
  stand_in_frame->vertices[1].z = 128 + head_z - stand_in_frame->z;
}

static int32_t WorldY(int32_t y, int32_t model_scale) {
  return y*model_scale/STANDIN_WORLD_UNIT;
}

UTEST(standin, a_rider_sits_on_the_highest_point_near_the_middle) {
  HeadAndHandFrame(0, 0, 10, 10);
  ASSERT_EQ(WorldY(HAND_Y, HALF_CRASHS_SCALE), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_rider_doesnt_sit_on_a_hand_raised_in_front) {
  HeadAndHandFrame(0, 0, 0, BEYOND_REACH);
  ASSERT_EQ(WorldY(HEAD_Y, HALF_CRASHS_SCALE), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_rider_doesnt_sit_on_a_hand_raised_behind) {
  HeadAndHandFrame(0, 0, 0, -BEYOND_REACH);
  ASSERT_EQ(WorldY(HEAD_Y, HALF_CRASHS_SCALE), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_rider_doesnt_sit_on_a_hand_raised_to_the_right) {
  HeadAndHandFrame(0, 0, BEYOND_REACH, 0);
  ASSERT_EQ(WorldY(HEAD_Y, HALF_CRASHS_SCALE), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_rider_doesnt_sit_on_a_hand_raised_to_the_left) {
  HeadAndHandFrame(0, 0, -BEYOND_REACH, 0);
  ASSERT_EQ(WorldY(HEAD_Y, HALF_CRASHS_SCALE), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_rider_sits_on_a_point_just_within_reach) {
  HeadAndHandFrame(0, 0, AT_REACH, AT_REACH);
  ASSERT_EQ(WorldY(HAND_Y, HALF_CRASHS_SCALE), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_bigger_models_reach_is_fewer_of_its_units) {
  HeadAndHandFrame(0, 0, 0, AT_REACH);
  ASSERT_EQ(WorldY(HEAD_Y, HALF_CRASHS_SCALE*2), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE*2));
}

UTEST(standin, a_rider_sits_on_the_highest_point_of_all_when_none_is_near_the_middle) {
  HeadAndHandFrame(0, BEYOND_REACH, 0, BEYOND_REACH);
  ASSERT_EQ(WorldY(HAND_Y, HALF_CRASHS_SCALE), StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_pose_with_no_vertices_seats_a_rider_on_the_floor) {
  HeadAndHandFrame(0, 0, 0, 0);
  stand_in_frame->length = 0;
  ASSERT_EQ(0, StandInSeatY(stand_in_frame, HALF_CRASHS_SCALE));
}

UTEST(standin, a_rider_rests_by_the_average_of_its_poses_lowest_points) {
  static uint32_t raised_words[32];
  svtx_frame *raised = reinterpret_cast<svtx_frame*>(raised_words);
  const svtx_frame *flap[] = { stand_in_frame, raised };

  TwoVertexFrame(stand_in_frame, 128, 10, 90);
  TwoVertexFrame(raised, 128, 30, 90);
  ASSERT_EQ(20*HALF_CRASHS_SCALE/STANDIN_WORLD_UNIT, StandInRestY(flap, 2, HALF_CRASHS_SCALE));
}

UTEST(standin, a_pose_with_no_vertices_has_no_height) {
  TwoVertexFrame(stand_in_frame, 128, 10, 90);
  stand_in_frame->length = 0;
  ASSERT_EQ(0, StandInHeightY(stand_in_frame, HALF_CRASHS_SCALE));
}

#define NO_FLOAT 0
#define NO_SPIN_LIFT 0
#define MODEL_HEIGHT 1000
#define MODEL_FLOAT  2000
#define SPIN_LIFT    3000

UTEST(standin, a_standing_models_top_is_its_height_above_the_floor) {
  ASSERT_EQ(MODEL_HEIGHT, StandInTopY(MODEL_HEIGHT, NO_FLOAT, NO_SPIN_LIFT));
}

UTEST(standin, a_spinning_models_top_is_its_lift_and_half_its_height) {
  ASSERT_EQ(SPIN_LIFT + MODEL_HEIGHT/2, StandInTopY(MODEL_HEIGHT, NO_FLOAT, SPIN_LIFT));
}

UTEST(standin, a_floating_models_top_is_its_float_and_its_height) {
  ASSERT_EQ(MODEL_FLOAT + MODEL_HEIGHT, StandInTopY(MODEL_HEIGHT, MODEL_FLOAT, NO_SPIN_LIFT));
}

UTEST(standin, a_spinning_models_top_ignores_its_float) {
  ASSERT_EQ(SPIN_LIFT + MODEL_HEIGHT/2, StandInTopY(MODEL_HEIGHT, MODEL_FLOAT, SPIN_LIFT));
}

UTEST(standin, a_standing_models_middle_is_half_its_height_up) {
  ASSERT_EQ(MODEL_HEIGHT/2, StandInModelMiddleY(MODEL_HEIGHT, NO_FLOAT, NO_SPIN_LIFT));
}

UTEST(standin, a_floating_models_middle_is_its_float_and_half_its_height) {
  ASSERT_EQ(MODEL_FLOAT + MODEL_HEIGHT/2, StandInModelMiddleY(MODEL_FLOAT + MODEL_HEIGHT, MODEL_FLOAT, NO_SPIN_LIFT));
}

UTEST(standin, a_spinning_models_middle_is_its_lift) {
  ASSERT_EQ(SPIN_LIFT, StandInModelMiddleY(SPIN_LIFT + MODEL_HEIGHT/2, MODEL_FLOAT, SPIN_LIFT));
}

UTEST(standin, a_gem_floats_40_percent_of_crashs_height_in_world_units) {
  ASSERT_EQ(STANDIN_CRASH_HEIGHT_Y*40/100, StandInFloatHeightY("Ge50G"));
}

UTEST(standin, an_unlisted_model_doesnt_float) {
  ASSERT_EQ(0, StandInFloatHeightY("PinSV"));
}

UTEST(standin, a_sprites_bottom_floats_lower_than_its_middle_by_half_its_height) {
  ASSERT_EQ(StandInFloatHeightY("FruiC") - STANDIN_CRASH_HEIGHT_Y/4, StandInSpriteFloatY("FruiC"));
}

UTEST(standin, a_model_topping_out_below_crashs_head_is_lifted_to_it) {
  ASSERT_EQ(STANDIN_CRASH_HEIGHT_Y/4, StandInHeadHeightLiftY(STANDIN_CRASH_HEIGHT_Y*3/4));
}

UTEST(standin, a_model_topping_out_at_crashs_head_isnt_lifted) {
  ASSERT_EQ(0, StandInHeadHeightLiftY(STANDIN_CRASH_HEIGHT_Y));
}

UTEST(standin, a_model_topping_out_above_crashs_head_isnt_lowered) {
  ASSERT_EQ(0, StandInHeadHeightLiftY(STANDIN_CRASH_HEIGHT_Y*2));
}

UTEST(standin, a_spin_part_way_through_a_frame_is_part_way_to_the_next) {
  ASSERT_GT(StandInSpin("Psr5G", 0, STANDIN_PART_ONE/2).round, StandInSpin("Psr5G", 0, 0).round);
  ASSERT_LT(StandInSpin("Psr5G", 0, STANDIN_PART_ONE/2).round, StandInSpin("Psr5G", 1, 0).round);
}

UTEST(standin, a_bob_part_way_through_a_frame_is_part_way_to_the_next) {
  ASSERT_GT(StandInBobY("PRE1G", 0, STANDIN_PART_ONE/2), StandInBobY("PRE1G", 0, 0));
  ASSERT_LT(StandInBobY("PRE1G", 0, STANDIN_PART_ONE/2), StandInBobY("PRE1G", 1, 0));
}

/* forward over 4 frames from 0, then back over 6 from 9 */
static standin_run Run(void) {
  standin_run run;

  memset(&run, 0, sizeof(run));
  run.length = 2;
  run.counts[0] = 4; run.firsts[0] = 0; run.steps[0] = 1;
  run.counts[1] = 6; run.firsts[1] = 9; run.steps[1] = -1;
  return run;
}

UTEST(standin, a_looped_move_plays_each_animation_in_turn_a_frame_each_game_frame) {
  standin_run run;
  int step;

  run = Run();
  EXPECT_EQ(2, StandInLoopedItem(&run, 2, &step));
  EXPECT_EQ(0, step);
  EXPECT_EQ(8, StandInLoopedItem(&run, 5, &step)); /* a frame into the second, back from 9 */
  EXPECT_EQ(1, step);
}

UTEST(standin, a_looped_moves_next_animation_follows_its_firsts_last_frame) {
  standin_run run;
  int step;

  run = Run();
  EXPECT_EQ(9, StandInLoopedItem(&run, 4, &step));
  EXPECT_EQ(1, step);
}

UTEST(standin, a_looped_move_goes_round_to_its_first_frame) {
  standin_run run;
  int step;

  run = Run();
  ASSERT_EQ(0, StandInLoopedItem(&run, 10, &step));
  ASSERT_EQ(0, step);
}

UTEST(standin, crash_is_spinning_while_his_spin_animation_shows) {
  ASSERT_TRUE(StandInCrashSpins("WiBlV"));
}

UTEST(standin, crash_isnt_spinning_once_his_spins_end_shows) {
  ASSERT_FALSE(StandInCrashSpins("WiGSV"));
}

static player_model GhostOf(const char *value) {
  player_model own;

  StandInParseModel(value, &own);
  return StandInGhostModel(&own);
}

UTEST(standin, crashs_ghost_is_crash_2s_angel) {
  char ghost[STANDIN_VALUE_MAX];
  player_model model = GhostOf("crash");

  StandInFormatModel(&model, ghost);
  ASSERT_STREQ("CdA0V@c2:03", ghost);
}

UTEST(standin, crash_2s_crashs_ghost_is_the_angel) {
  char ghost[STANDIN_VALUE_MAX];
  player_model model = GhostOf("Cr10V@c2:20");

  StandInFormatModel(&model, ghost);
  ASSERT_STREQ("CdA0V@c2:03", ghost);
}

UTEST(standin, crash_3s_crashs_ghost_is_the_angel) {
  char ghost[STANDIN_VALUE_MAX];
  player_model model = GhostOf("Cr10V@c3:02");

  StandInFormatModel(&model, ghost);
  ASSERT_STREQ("CdA0V@c2:03", ghost);
}

UTEST(standin, another_models_ghost_is_itself) {
  char ghost[STANDIN_VALUE_MAX];
  player_model model = GhostOf("BD10V@09");

  StandInFormatModel(&model, ghost);
  ASSERT_STREQ("BD10V@09", ghost);
}

static player_model SlidesAs(const char *value) {
  player_model own;

  StandInParseModel(value, &own);
  return StandInSlideModel(&own);
}

UTEST(standin, crash_slides_as_crash_2s) {
  char slides_as[STANDIN_VALUE_MAX];
  player_model model = SlidesAs("crash");

  StandInFormatModel(&model, slides_as);
  ASSERT_STREQ("Cr10V@c2:20", slides_as);
}

UTEST(standin, another_model_slides_as_itself) {
  char slides_as[STANDIN_VALUE_MAX];
  player_model model = SlidesAs("BD10V@09");

  StandInFormatModel(&model, slides_as);
  ASSERT_STREQ("BD10V@09", slides_as);
}

UTEST(standin, crash_2s_crash_has_a_slide) {
  ASSERT_STREQ("CrS1V", StandInCharacterAnim("Cr102", STANDIN_MOVE_SLIDE, 0));
}

UTEST(standin, a_slide_is_shown_by_a_model_that_has_one) {
  ASSERT_EQ(STANDIN_MOVE_SLIDE, StandInShownMove("Cr102", STANDIN_MOVE_SLIDE, "WiBlV", 1));
}

UTEST(standin, a_model_with_no_slide_runs_as_it_slides) {
  ASSERT_EQ(STANDIN_MOVE_RUN, StandInShownMove("Pin1G", STANDIN_MOVE_SLIDE, "WiBlV", 1));
}
