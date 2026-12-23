#include "utest.h"
#include "pc/mapfollow.h"
#include "pc/playerpair.h"
#include "pc/titlestate.h"

#define STEP 0x1000

#define ONE_PLAYER 0
#define TWO_PLAYERS 1

UTEST(playerpair, the_main_menu_shows_its_pair_in_co_op) {
  ASSERT_EQ(MAIN_MENU_PAIR, PlayerPairFor(TWO_PLAYERS, LID_TITLE, TITLE_STATE_MAIN_MENU));
}

UTEST(playerpair, the_main_menu_shows_no_pair_playing_alone) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairFor(ONE_PLAYER, LID_TITLE, TITLE_STATE_MAIN_MENU));
}

UTEST(playerpair, the_island_map_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairFor(TWO_PLAYERS, LID_TITLE, TITLE_STATE_MAP));
}

UTEST(playerpair, the_options_screen_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairFor(TWO_PLAYERS, LID_TITLE, TITLE_STATE_OPTIONS));
}

UTEST(playerpair, the_password_screen_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairFor(TWO_PLAYERS, LID_TITLE, TITLE_STATE_PASSWORD));
}

UTEST(playerpair, the_game_over_screen_shows_its_pair_in_co_op) {
  ASSERT_EQ(GAME_OVER_PAIR, PlayerPairFor(TWO_PLAYERS, LID_TITLE, TITLE_STATE_GAME_OVER));
}

UTEST(playerpair, the_game_over_screen_shows_no_pair_playing_alone) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairFor(ONE_PLAYER, LID_TITLE, TITLE_STATE_GAME_OVER));
}

UTEST(playerpair, the_level_end_screen_shows_its_pair_in_co_op) {
  ASSERT_EQ(LEVEL_END_PAIR, PlayerPairFor(TWO_PLAYERS, LID_LEVELEND, NO_TITLE_SCREEN));
}

UTEST(playerpair, the_level_end_screen_shows_no_pair_playing_alone) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairFor(ONE_PLAYER, LID_LEVELEND, NO_TITLE_SCREEN));
}

UTEST(playerpair, a_level_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairFor(TWO_PLAYERS, LID_BOULDERS, NO_TITLE_SCREEN));
}

static vec At(int32_t x, int32_t y, int32_t z) {
  vec at = { x, y, z };
  return at;
}

UTEST(playerpair, the_main_menus_players_stand_the_menus_gap_apart) {
  ASSERT_EQ(MAIN_MENU_PAIR_GAP, PlayerPairGap(MAIN_MENU_PAIR));
}

UTEST(playerpair, the_main_menus_pair_is_shown_right_down_and_back_from_where_its_code_puts_it) {
  vec shown;

  shown = PlayerPairShownAt(MAIN_MENU_PAIR, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(STEP + MAIN_MENU_PAIR_RIGHT, shown.x);
  ASSERT_EQ(2*STEP - MAIN_MENU_PAIR_DOWN, shown.y);
  ASSERT_EQ(3*STEP - MAIN_MENU_PAIR_BACK, shown.z);
}

UTEST(playerpair, a_lone_player_is_shown_where_the_game_puts_crash) {
  vec shown;

  shown = PlayerPairShownAt(NO_PLAYER_PAIR, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(STEP, shown.x);
  ASSERT_EQ(2*STEP, shown.y);
  ASSERT_EQ(3*STEP, shown.z);
}

#define IS_CRASH 1
#define IS_A_MODEL 0

UTEST(playerpair, a_lone_model_stands_back_on_the_main_menu) {
  ASSERT_EQ(MAIN_MENU_LONE_MODEL, PlayerPairForLonePlayer(IS_A_MODEL, TITLE_STATE_MAIN_MENU));
}

UTEST(playerpair, a_lone_crash_keeps_the_main_menus_close_up) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairForLonePlayer(IS_CRASH, TITLE_STATE_MAIN_MENU));
}

UTEST(playerpair, a_lone_model_runs_where_crash_would_on_the_game_over_screen) {
  ASSERT_EQ(NO_PLAYER_PAIR, PlayerPairForLonePlayer(IS_A_MODEL, TITLE_STATE_GAME_OVER));
}

UTEST(playerpair, a_lone_model_is_shown_as_far_down_and_back_as_the_main_menus_pair) {
  vec shown;

  shown = PlayerPairShownAt(MAIN_MENU_LONE_MODEL, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(2*STEP - MAIN_MENU_PAIR_DOWN, shown.y);
  ASSERT_EQ(3*STEP - MAIN_MENU_PAIR_BACK, shown.z);
}

UTEST(playerpair, a_lone_model_is_shown_midway_between_where_the_main_menus_pair_stand) {
  vec shown;

  shown = PlayerPairShownAt(MAIN_MENU_LONE_MODEL, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(STEP + MAIN_MENU_PAIR_RIGHT - MAIN_MENU_PAIR_GAP/2, shown.x);
}

UTEST(playerpair, the_main_menu_lifts_a_model_to_crashs_head) {
  ASSERT_TRUE(PlayerPairLiftsModelsToHead(TITLE_STATE_MAIN_MENU));
}

UTEST(playerpair, the_game_over_screen_leaves_a_model_on_the_floor) {
  ASSERT_FALSE(PlayerPairLiftsModelsToHead(TITLE_STATE_GAME_OVER));
}

static vec PlayerTwoShownAt(player_pair pair, vec player_one) {
  ang facing = {};
  map_trail_spot beside;

  beside = MapFollowerSpotToLeft(player_one, facing, PlayerPairGap(pair));
  return PlayerPairShownAt(pair, beside.trans);
}

UTEST(playerpair, player_two_runs_where_crash_does_on_the_game_over_screen) {
  vec crash_at = At(STEP, 2*STEP, 3*STEP);
  vec shown;

  shown = PlayerTwoShownAt(GAME_OVER_PAIR, crash_at);
  ASSERT_EQ(crash_at.x, shown.x);
  ASSERT_EQ(crash_at.y, shown.y);
  ASSERT_EQ(crash_at.z, shown.z);
}

UTEST(playerpair, player_one_runs_ahead_of_player_two_on_the_game_over_screen) {
  vec crash_at = At(STEP, 0, 0);

  ASSERT_GT(PlayerPairShownAt(GAME_OVER_PAIR, crash_at).x, PlayerTwoShownAt(GAME_OVER_PAIR, crash_at).x);
}

UTEST(playerpair, the_level_ends_pair_is_centred_on_player_ones_pedestal) {
  vec pedestal = At(5*STEP, 0, 0);
  int32_t one_x, two_x;

  one_x = PlayerPairShownAt(LEVEL_END_PAIR, pedestal).x;
  two_x = PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).x;
  ASSERT_EQ(pedestal.x, (one_x + two_x) / 2);
}

UTEST(playerpair, player_two_is_left_of_player_one_on_the_level_end_screen) {
  vec pedestal = At(5*STEP, 0, 0);

  ASSERT_LT(PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).x, PlayerPairShownAt(LEVEL_END_PAIR, pedestal).x);
}

UTEST(playerpair, the_level_ends_pair_stands_at_the_pedestals_height) {
  vec pedestal = At(0, 2*STEP, 0);

  ASSERT_EQ(2*STEP, PlayerPairShownAt(LEVEL_END_PAIR, pedestal).y);
  ASSERT_EQ(2*STEP, PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).y);
}

UTEST(playerpair, the_level_ends_pair_stands_at_the_pedestals_depth) {
  vec pedestal = At(0, 0, 3*STEP);

  ASSERT_EQ(3*STEP, PlayerPairShownAt(LEVEL_END_PAIR, pedestal).z);
  ASSERT_EQ(3*STEP, PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).z);
}
