#include <string.h>
#include "utest.h"
#include "pc/settings.h"
#include "pc/standin.h"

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

UTEST(standin, crash_sets_a_player_back_to_crash) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("p1_model = BD10V@09", &s));
  ASSERT_EQ(1, SettingsParseLine("p1_model = Crash", &s));
  ASSERT_TRUE(StandInIsCrash(&s.models[0]));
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

/* a model with two textured polygon kinds, on pages WillT and BA10T, and a flat-coloured one between;
   texinfo_count counts their words. what follows them only looks like another */
static uint32_t model_words[64];
static tgeo_header *model = (tgeo_header*)model_words;
static nsd_pte will_page, box_page;
static int has_box_page;

static tgeo_texinfo *Textured(uint8_t *at, char *page) {
  tgeo_texinfo *info;

  info = (tgeo_texinfo*)at;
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
  at = (uint8_t*)model->texinfos;
  first = Textured(at, "WillT");
  at += sizeof(tgeo_texinfo);
  flat = (tgeo_colinfo*)at;
  flat->type = 0;
  flat->r = 0x12;
  at += sizeof(tgeo_colinfo);
  second = Textured(at, "BA10T");
  at += sizeof(tgeo_texinfo);
  past = Textured(at, "WillT");
  has_box_page = 1;
}

static nsd_pte *Probe(eid_t tpage) {
  if (tpage == NSStringToEID("WillT")) { return &will_page; }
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
