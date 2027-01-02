#include <string>
#include "utest.h"
#include "pc/time_trial.h"

static const uint32_t levels_with_a_time_trial[] = {
  LID_TEST, LID_CORTEXPOWER, LID_GENERATORROOM, LID_HEAVYMACHINERY, LID_TOXICWASTE, LID_NSANITYBEACH,
  LID_JUNGLEROLLERS, LID_BOULDERS, LID_UPSTREAM, LID_HOGWILD, LID_THEGREATGATE, LID_BOULDERDASH,
  LID_ROADTONOWHERE, LID_ROLLINGSTONES, LID_THEHIGHROAD, LID_UPTHECREEK, LID_NATIVEFORTRESS, LID_TEMPLERUINS,
  LID_JAWSOFDARKNESS, LID_WHOLEHOG, LID_THELOSTCITY, LID_STORMYASCENT, LID_SUNSETVISTA, LID_LIGHTSOUT,
  LID_THELAB, LID_FUMBLINGINTHEDARK, LID_SLIPPERYCLIMB, LID_CASTLEMACHINERY,
};

static const uint32_t levels_without_one[] = {
  LID_PAPUPAPU, LID_RIPPERROO, LID_KOALAKONG, LID_PINSTRIPE, LID_DRNBRIO, LID_DRNEOCORTEX,
  LID_BONUS, LID_BONUSTAWNA1, LID_BONUSTAWNA2, LID_BONUSBRIO, LID_BONUSCORTEX,
  LID_THEGREATHALL, LID_TITLE, LID_LEVELEND, LID_INTRO, LID_GAMEWIN,
};

UTEST(time_trial, every_level_and_a_custom_one_have_a_time_trial) {
  for (uint32_t lid : levels_with_a_time_trial)
    EXPECT_TRUE_MSG(LevelHasTimeTrial(lid), std::to_string(lid).c_str());
}

UTEST(time_trial, bosses_bonus_rounds_and_screens_have_none) {
  for (uint32_t lid : levels_without_one)
    EXPECT_FALSE_MSG(LevelHasTimeTrial(lid), std::to_string(lid).c_str());
}

UTEST(time_trial, a_level_has_a_clock_with_the_setting_on) {
  time_trial_mode mode = { 1, 0, 0 };

  ASSERT_TRUE(TimeTrialHasClock(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_level_has_no_clock_with_the_setting_off) {
  time_trial_mode mode = { 0, 0, 0 };

  ASSERT_FALSE(TimeTrialHasClock(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_level_has_no_clock_in_co_op) {
  time_trial_mode mode = { 1, 1, 0 };

  ASSERT_FALSE(TimeTrialHasClock(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_level_has_no_clock_in_the_demo) {
  time_trial_mode mode = { 1, 0, 1 };

  ASSERT_FALSE(TimeTrialHasClock(&mode, LID_NSANITYBEACH));
}

UTEST(time_trial, a_boss_has_no_clock_with_the_setting_on) {
  time_trial_mode mode = { 1, 0, 0 };

  ASSERT_FALSE(TimeTrialHasClock(&mode, LID_PAPUPAPU));
}
