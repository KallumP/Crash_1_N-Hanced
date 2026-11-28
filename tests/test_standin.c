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
