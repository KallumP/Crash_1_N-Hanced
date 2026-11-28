#include <string.h>
#include "utest.h"
#include "launcher/model_list.h"

static int Find(const char *value) {
  player_model model;

  StandInParseModel(value, &model);
  return ModelListFind(&model);
}

static const char *Name(const char *value) {
  static char code[STANDIN_VALUE_MAX];
  player_model model;

  StandInParseModel(value, &model);
  return ModelListName(&model, code);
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
  ASSERT_STREQ("Aku Aku crate", Name("BD10V@03"));
}

UTEST(model_list, a_model_the_list_hasnt_is_named_by_its_code) {
  ASSERT_EQ(-1, Find("BE10V@03"));
  ASSERT_STREQ("BE10V@03", Name("BE10V@03"));
}

UTEST(model_list, a_model_is_found_by_its_animation_whichever_level_its_from) {
  ASSERT_EQ(Find("BD10V@03"), Find("BD10V@09"));
  ASSERT_STREQ("Aku Aku crate", Name("BD10V@09"));
}
