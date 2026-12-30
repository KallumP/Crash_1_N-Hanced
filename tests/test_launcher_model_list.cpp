#include <string.h>
#include "utest.h"
#include "launcher/model_list.h"

static int Find(const char *value) {
  player_model model;

  StandInParseModel(value, &model);
  return ModelListFind(&model);
}

static const char *Name(const char *value) {
  static char text[MODEL_LIST_NAME_MAX];
  player_model model;

  StandInParseModel(value, &model);
  return ModelListName(&model, text);
}

UTEST(model_list, crash_comes_first) {
  player_model model;

  ASSERT_TRUE(model_list_count > 1);
  ASSERT_STREQ("Crash", model_list[0].name);
  ASSERT_EQ(1, StandInParseModel(model_list[0].value, &model));
  ASSERT_TRUE(StandInIsCrash(&model));
}

UTEST(model_list, every_model_listed_is_a_setting_the_game_reads) {
  player_model model;
  int i;

  for (i=0;i<model_list_count;i++)
    ASSERT_EQ(1, StandInParseModel(model_list[i].value, &model));
}

UTEST(model_list, each_model_is_listed_once) {
  int i;

  for (i=0;i<model_list_count;i++)
    ASSERT_EQ(i, Find(model_list[i].value));
}

UTEST(model_list, a_listed_model_is_named_by_the_list) {
  ASSERT_STREQ("Crash", Name("crash"));
  ASSERT_STREQ("Pinstripe", Name("PinSV@08"));
  ASSERT_STREQ("Cortex", Name("CS1BV@34"));
  ASSERT_STREQ("Mutant N. Brio", Name("BM1rV@1b"));
  ASSERT_STREQ("Tawna and Crash", Name("Ta1VV@39"));
  ASSERT_STREQ("Spit roast hog", Name("NS1hV@11"));
  ASSERT_STREQ("Lab assistant (Stormy Ascent)", Name("LW1EV@22"));
  ASSERT_STREQ("Butterfly", Name("JuB9V@09"));
  ASSERT_STREQ("Bat", Name("Ba1sV@1c"));
  ASSERT_STREQ("Walking lizard", Name("Ig1wV@20"));
  ASSERT_STREQ("Dog (cut)", Name("GD15V@06"));
  ASSERT_STREQ("Spiked robot", Name("PREAV@03"));
  ASSERT_STREQ("Robot", Name("PRSSV@03"));
  ASSERT_STREQ("Camera robot", Name("Psr5V@05"));
  ASSERT_STREQ("River plant", Name("RV1fV@0f"));
  ASSERT_STREQ("Aku Aku crate", Name("BD10V@03"));
}

UTEST(model_list, a_crash_2_or_3_models_name_says_its_game) {
  EXPECT_STREQ("Crash (Crash 2)", Name("Cr10V@c2:20"));
  EXPECT_STREQ("Crash (Crash 3)", Name("Cr10V@c3:02"));
}

UTEST(model_list, a_model_the_list_hasnt_is_named_by_its_code) {
  ASSERT_EQ(-1, Find("BE10V@03"));
  ASSERT_STREQ("BE10V@03", Name("BE10V@03"));
}

UTEST(model_list, a_model_is_found_by_its_animation_whichever_level_its_from) {
  ASSERT_EQ(Find("BD10V@03"), Find("BD10V@09"));
  ASSERT_STREQ("Aku Aku crate", Name("BD10V@09"));
}

static int IsCrate(const model_choice *choice) {
  return !strcmp(choice->group, "Crates") || (choice->kind && !strcmp(choice->kind, "Crates"));
}

UTEST(model_list, each_crate_is_listed_for_one_game) {
  int i, k;

  for (i=0;i<model_list_count;i++) {
    for (k=0;k<i;k++) {
      if (IsCrate(&model_list[i]) && IsCrate(&model_list[k])) { EXPECT_STRNE(model_list[k].name, model_list[i].name); }
    }
  }
}

UTEST(model_list, no_two_models_of_a_heading_and_kind_share_a_name) {
  int i, k;

  for (i=0;i<model_list_count;i++) {
    for (k=0;k<i;k++) {
      if (strcmp(model_list[i].group, model_list[k].group) || model_list[i].kind != model_list[k].kind) { continue; }
      EXPECT_STRNE(model_list[k].name, model_list[i].name);
    }
  }
}

UTEST(model_list, crash_has_a_heading_of_its_own_first) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];

  ASSERT_TRUE(ModelListHeadings(headings) > 1);
  ASSERT_STREQ("Crash", headings[0]);
}

UTEST(model_list, the_headings_are_in_the_order_theyre_listed) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];

  ASSERT_EQ(7, ModelListHeadings(headings));
  ASSERT_STREQ("Characters", headings[1]);
  ASSERT_STREQ("Enemies", headings[2]);
  ASSERT_STREQ("Crates", headings[3]);
  ASSERT_STREQ("Pickups", headings[4]);
  ASSERT_STREQ("Crash 2", headings[5]);
  ASSERT_STREQ("Crash 3", headings[6]);
}

static int HeadingOf(const char *value, const char *headings[]) {
  player_model model;

  StandInParseModel(value, &model);
  return ModelListHeadingOf(&model, headings, ModelListHeadings(headings));
}

UTEST(model_list, crash_3s_coco_is_under_crash_3) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];

  ASSERT_STREQ("Crash 3", headings[HeadingOf("Si10V@c3:0a", headings)]);
  ASSERT_STREQ("Coco (Crash 3)", Name("Si10V@c3:0a"));
}

UTEST(model_list, crash_3s_fake_crash_is_under_crash_3) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];

  ASSERT_STREQ("Crash 3", headings[HeadingOf("FC10V@c3:0b", headings)]);
  ASSERT_STREQ("Fake Crash (Crash 3)", Name("FC10V@c3:0b"));
}

UTEST(model_list, crash_2s_models_are_named_by_the_list) {
  EXPECT_STREQ("Crash (Crash 2)", Name("Cr10V@c2:20"));
  EXPECT_STREQ("Komodo Moe (Crash 2)", Name("Km58V@c2:08"));
  EXPECT_STREQ("Gorilla (Crash 2)", Name("Go3fV@c2:0f"));
  EXPECT_STREQ("Rat (Crash 2)", Name("Sw2bV@c2:1e"));
  EXPECT_STREQ("Nitro crate (Crash 2)", Name("Bn10V@c2:03"));
  EXPECT_STREQ("Crystal (Crash 2)", Name("Cry1V@c2:02"));
  EXPECT_STREQ("Polar (Crash 2)", Name("Cf1tV@c2:1d"));
}

UTEST(model_list, crash_3s_models_are_named_by_the_list) {
  EXPECT_STREQ("Crash (Crash 3)", Name("Cr10V@c3:02"));
  EXPECT_STREQ("N. Tropy (Crash 3)", Name("Nn54V@c3:04"));
  EXPECT_STREQ("Dingodile (Crash 3)", Name("DS13V@c3:03"));
  EXPECT_STREQ("Wizard (Crash 3)", Name("WA1fV@c3:0f"));
  EXPECT_STREQ("Iron checkpoint crate (Crash 3)", Name("Bo10V@c3:0c"));
}

UTEST(model_list, crash_3s_models_are_of_the_kinds_crash_1s_are) {
  const char *kinds[MODEL_LIST_KINDS_MAX];

  ASSERT_EQ(4, ModelListKinds("Crash 3", kinds));
  EXPECT_STREQ("Characters", kinds[0]);
  EXPECT_STREQ("Enemies", kinds[1]);
  EXPECT_STREQ("Crates", kinds[2]);
  EXPECT_STREQ("Pickups", kinds[3]);
}

UTEST(model_list, crash_2s_models_are_of_the_kinds_crash_1s_are) {
  const char *kinds[MODEL_LIST_KINDS_MAX];

  ASSERT_EQ(4, ModelListKinds("Crash 2", kinds));
  EXPECT_STREQ("Characters", kinds[0]);
  EXPECT_STREQ("Enemies", kinds[1]);
  EXPECT_STREQ("Crates", kinds[2]);
  EXPECT_STREQ("Pickups", kinds[3]);
}

UTEST(model_list, a_heading_of_crash_1s_models_has_no_kinds) {
  const char *kinds[MODEL_LIST_KINDS_MAX];

  ASSERT_EQ(0, ModelListKinds("Characters", kinds));
}

UTEST(model_list, a_crash_3_model_is_of_its_kind) {
  player_model model;

  StandInParseModel("Si10V@c3:0a", &model);
  ASSERT_STREQ("Characters", ModelListKindOf(&model));
}

UTEST(model_list, a_crash_1_model_is_of_no_kind) {
  player_model model;

  StandInParseModel("PinSV@08", &model);
  ASSERT_TRUE(ModelListKindOf(&model) == 0);
}

UTEST(model_list, a_model_the_list_hasnt_is_of_no_kind) {
  player_model model;

  StandInParseModel("BE10V@03", &model);
  ASSERT_TRUE(ModelListKindOf(&model) == 0);
}

UTEST(model_list, an_animation_of_crash_3_isnt_crash_2s_of_the_same_name) {
  ASSERT_EQ(-1, Find("FC10V@c2:0b"));
}

UTEST(model_list, an_animation_of_crash_2_isnt_crash_1s_of_the_same_name) {
  ASSERT_EQ(-1, Find("ChA1V@c2:0a"));
}

UTEST(model_list, a_model_is_under_its_heading) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];
  player_model model;
  int count;

  count = ModelListHeadings(headings);
  StandInParseModel("crash", &model);
  ASSERT_EQ(0, ModelListHeadingOf(&model, headings, count));
  StandInParseModel("PinSV@08", &model);
  ASSERT_EQ(1, ModelListHeadingOf(&model, headings, count));
  StandInParseModel("BD10V@09", &model);
  ASSERT_EQ(3, ModelListHeadingOf(&model, headings, count));
}

UTEST(model_list, bosses_and_characters_share_a_heading_and_enemies_have_their_own) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];
  player_model model;
  int count;

  count = ModelListHeadings(headings);
  StandInParseModel("Ta1BV@24", &model);
  ASSERT_EQ(1, ModelListHeadingOf(&model, headings, count));
  StandInParseModel("Na1iV@12", &model);
  ASSERT_EQ(2, ModelListHeadingOf(&model, headings, count));
  StandInParseModel("Cr19V@09", &model);
  ASSERT_EQ(2, ModelListHeadingOf(&model, headings, count));
}

UTEST(model_list, aku_aku_is_a_pickup) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];
  player_model model;
  int count;

  count = ModelListHeadings(headings);
  StandInParseModel("WD10V@03", &model);
  ASSERT_EQ(4, ModelListHeadingOf(&model, headings, count));
}

UTEST(model_list, a_model_the_list_hasnt_is_under_no_heading) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];
  player_model model;
  int count;

  count = ModelListHeadings(headings);
  StandInParseModel("BE10V@03", &model);
  ASSERT_EQ(-1, ModelListHeadingOf(&model, headings, count));
}

UTEST(model_list, pickups_are_sprites_named_by_the_list) {
  ASSERT_STREQ("Wumpa fruit", Name("FruiC#0@09"));
  ASSERT_STREQ("Extra life", Name("FruiC#2@09"));
  ASSERT_STREQ("Tawna token", Name("FruiC#5@09"));
  ASSERT_STREQ("N. Brio token", Name("FruiC#4@15"));
  ASSERT_STREQ("Cortex token", Name("FruiC#3@1d"));
}

UTEST(model_list, a_sprite_is_told_from_its_objects_others) {
  ASSERT_NE(Find("FruiC#0@09"), Find("FruiC#2@09"));
  ASSERT_EQ(-1, Find("FruiC#1@09"));
  ASSERT_STREQ("FruiC#1@09", Name("FruiC#1@09"));
}

UTEST(model_list, the_gems_and_key_are_named_by_colour) {
  ASSERT_STREQ("Clear gem", Name("Gc10V@03"));
  ASSERT_STREQ("Blue gem", Name("Ge10V@03"));
  ASSERT_STREQ("Red gem", Name("Ge20V@14"));
  ASSERT_STREQ("Orange gem", Name("Ge30V@0f"));
  ASSERT_STREQ("Purple gem", Name("Ge40V@13"));
  ASSERT_STREQ("Green gem", Name("Ge50V@0c"));
  ASSERT_STREQ("Yellow gem", Name("Ge60V@12"));
  ASSERT_STREQ("Key", Name("Gk10V@24"));
}

UTEST(model_list, crashs_heading_is_the_crash_heading) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];

  ModelListHeadings(headings);
  ASSERT_TRUE(ModelListIsCrashHeading(headings[0]));
  ASSERT_FALSE(ModelListIsCrashHeading(headings[1]));
}
