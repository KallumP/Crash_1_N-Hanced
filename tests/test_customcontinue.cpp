#include "utest.h"
#include "common.h"
#include "pc/customcontinue.h"
#include "pc/titlestate.h"

UTEST(customcontinue, yes_after_a_custom_level_restarts_it) {
  ASSERT_TRUE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_GAME_OVER, TITLE_STATE_MAP));
}

UTEST(customcontinue, yes_after_one_of_the_games_levels_goes_to_the_map) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_BOULDERS, TITLE_STATE_GAME_OVER, TITLE_STATE_MAP));
}

UTEST(customcontinue, no_after_a_custom_level_goes_to_the_main_menu) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_GAME_OVER, TITLE_STATE_MAIN_MENU));
}

UTEST(customcontinue, a_custom_level_waits_while_game_over_is_still_asking) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_GAME_OVER, TITLE_STATE_GAME_OVER));
}

UTEST(customcontinue, the_main_menu_can_open_the_map_after_a_custom_level) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_MAIN_MENU, TITLE_STATE_MAP));
}
