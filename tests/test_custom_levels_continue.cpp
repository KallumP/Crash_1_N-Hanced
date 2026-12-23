#include "utest.h"
#include "common.h"
#include "pc/custom_levels_continue.h"
#include "pc/titlestate.h"

UTEST(custom_levels_continue, yes_after_a_custom_level_restarts_it) {
  ASSERT_TRUE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_GAME_OVER, TITLE_STATE_MAP));
}

UTEST(custom_levels_continue, yes_after_one_of_the_games_levels_goes_to_the_map) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_BOULDERS, TITLE_STATE_GAME_OVER, TITLE_STATE_MAP));
}

UTEST(custom_levels_continue, no_after_a_custom_level_goes_to_the_main_menu) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_GAME_OVER, TITLE_STATE_MAIN_MENU));
}

UTEST(custom_levels_continue, a_custom_level_waits_while_game_over_is_still_asking) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_GAME_OVER, TITLE_STATE_GAME_OVER));
}

UTEST(custom_levels_continue, the_main_menu_can_open_the_map_after_a_custom_level) {
  ASSERT_FALSE(YesRestartsCustomLevel(LID_TEST, TITLE_STATE_MAIN_MENU, TITLE_STATE_MAP));
}
