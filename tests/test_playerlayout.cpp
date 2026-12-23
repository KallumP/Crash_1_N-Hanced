#include "utest.h"
#include "pc/mapfollow.h"
#include "pc/playerlayout.h"
#include "pc/titlestate.h"

#define STEP 0x1000

UTEST(playerlayout, the_main_menu_shows_its_pair_in_co_op) {
  ASSERT_EQ(MAIN_MENU_PAIR, PlayerLayoutFor(BOTH_PLAYERS, LID_TITLE, TITLE_STATE_MAIN_MENU));
}

UTEST(playerlayout, a_lone_crash_keeps_the_main_menus_close_up) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(LONE_CRASH, LID_TITLE, TITLE_STATE_MAIN_MENU));
}

UTEST(playerlayout, the_island_map_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(BOTH_PLAYERS, LID_TITLE, TITLE_STATE_MAP));
}

UTEST(playerlayout, the_options_screen_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(BOTH_PLAYERS, LID_TITLE, TITLE_STATE_OPTIONS));
}

UTEST(playerlayout, the_password_screen_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(BOTH_PLAYERS, LID_TITLE, TITLE_STATE_PASSWORD));
}

UTEST(playerlayout, the_game_over_screen_shows_its_pair_in_co_op) {
  ASSERT_EQ(GAME_OVER_PAIR, PlayerLayoutFor(BOTH_PLAYERS, LID_TITLE, TITLE_STATE_GAME_OVER));
}

UTEST(playerlayout, the_game_over_screen_shows_no_pair_playing_alone) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(LONE_CRASH, LID_TITLE, TITLE_STATE_GAME_OVER));
}

UTEST(playerlayout, the_level_end_screen_shows_its_pair_in_co_op) {
  ASSERT_EQ(LEVEL_END_PAIR, PlayerLayoutFor(BOTH_PLAYERS, LID_LEVELEND, NO_TITLE_SCREEN));
}

UTEST(playerlayout, the_level_end_screen_shows_no_pair_playing_alone) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(LONE_CRASH, LID_LEVELEND, NO_TITLE_SCREEN));
}

UTEST(playerlayout, a_level_shows_no_pair) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(BOTH_PLAYERS, LID_BOULDERS, NO_TITLE_SCREEN));
}

static vec At(int32_t x, int32_t y, int32_t z) {
  vec at = { x, y, z };
  return at;
}

UTEST(playerlayout, the_main_menus_players_stand_the_menus_gap_apart) {
  ASSERT_EQ(MAIN_MENU_PAIR_GAP, PlayerLayoutGap(MAIN_MENU_PAIR));
}

UTEST(playerlayout, the_main_menus_pair_is_shown_right_down_and_back_from_where_its_code_puts_it) {
  vec shown;

  shown = PlayerLayoutShownAt(MAIN_MENU_PAIR, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(STEP + MAIN_MENU_PAIR_RIGHT, shown.x);
  ASSERT_EQ(2*STEP - MAIN_MENU_PAIR_DOWN, shown.y);
  ASSERT_EQ(3*STEP - MAIN_MENU_PAIR_BACK, shown.z);
}

UTEST(playerlayout, a_lone_model_stands_back_on_the_main_menu) {
  ASSERT_EQ(MAIN_MENU_LONE_MODEL, PlayerLayoutFor(LONE_MODEL, LID_TITLE, TITLE_STATE_MAIN_MENU));
}

UTEST(playerlayout, a_lone_model_runs_where_crash_would_on_the_game_over_screen) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(LONE_MODEL, LID_TITLE, TITLE_STATE_GAME_OVER));
}

UTEST(playerlayout, a_lone_model_stands_where_crash_would_on_the_level_end_screen) {
  ASSERT_EQ(NO_PLAYER_LAYOUT, PlayerLayoutFor(LONE_MODEL, LID_LEVELEND, NO_TITLE_SCREEN));
}

UTEST(playerlayout, a_lone_model_is_shown_as_far_down_and_back_as_the_main_menus_pair) {
  vec shown;

  shown = PlayerLayoutShownAt(MAIN_MENU_LONE_MODEL, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(2*STEP - MAIN_MENU_PAIR_DOWN, shown.y);
  ASSERT_EQ(3*STEP - MAIN_MENU_PAIR_BACK, shown.z);
}

UTEST(playerlayout, a_lone_model_is_shown_midway_between_where_the_main_menus_pair_stand) {
  vec shown;

  shown = PlayerLayoutShownAt(MAIN_MENU_LONE_MODEL, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(STEP + MAIN_MENU_PAIR_RIGHT - MAIN_MENU_PAIR_GAP/2, shown.x);
}

UTEST(playerlayout, the_main_menus_pair_lifts_a_model_to_crashs_head) {
  ASSERT_TRUE(PlayerLayoutLiftsModelsToHead(MAIN_MENU_PAIR));
}

UTEST(playerlayout, the_main_menu_lifts_a_lone_model_to_crashs_head) {
  ASSERT_TRUE(PlayerLayoutLiftsModelsToHead(MAIN_MENU_LONE_MODEL));
}

UTEST(playerlayout, the_game_over_screens_pair_leaves_a_model_on_the_floor) {
  ASSERT_FALSE(PlayerLayoutLiftsModelsToHead(GAME_OVER_PAIR));
}

static vec PlayerTwoShownAt(player_layout layout, vec player_one) {
  ang facing = {};
  map_trail_spot beside;

  beside = MapFollowerSpotToLeft(player_one, facing, PlayerLayoutGap(layout));
  return PlayerLayoutShownAt(layout, beside.trans);
}

UTEST(playerlayout, player_two_runs_where_crash_does_on_the_game_over_screen) {
  vec crash_at = At(STEP, 2*STEP, 3*STEP);
  vec shown;

  shown = PlayerTwoShownAt(GAME_OVER_PAIR, crash_at);
  ASSERT_EQ(crash_at.x, shown.x);
  ASSERT_EQ(crash_at.y, shown.y);
  ASSERT_EQ(crash_at.z, shown.z);
}

UTEST(playerlayout, player_one_runs_ahead_of_player_two_on_the_game_over_screen) {
  vec crash_at = At(STEP, 0, 0);

  ASSERT_GT(PlayerLayoutShownAt(GAME_OVER_PAIR, crash_at).x, PlayerTwoShownAt(GAME_OVER_PAIR, crash_at).x);
}

UTEST(playerlayout, the_level_ends_pair_is_centred_on_player_ones_pedestal) {
  vec pedestal = At(5*STEP, 0, 0);
  int32_t one_x, two_x;

  one_x = PlayerLayoutShownAt(LEVEL_END_PAIR, pedestal).x;
  two_x = PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).x;
  ASSERT_EQ(pedestal.x, (one_x + two_x) / 2);
}

UTEST(playerlayout, player_two_is_left_of_player_one_on_the_level_end_screen) {
  vec pedestal = At(5*STEP, 0, 0);

  ASSERT_LT(PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).x, PlayerLayoutShownAt(LEVEL_END_PAIR, pedestal).x);
}

UTEST(playerlayout, the_level_ends_pair_stands_at_the_pedestals_height) {
  vec pedestal = At(0, 2*STEP, 0);

  ASSERT_EQ(2*STEP, PlayerLayoutShownAt(LEVEL_END_PAIR, pedestal).y);
  ASSERT_EQ(2*STEP, PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).y);
}

UTEST(playerlayout, the_level_ends_pair_stands_at_the_pedestals_depth) {
  vec pedestal = At(0, 0, 3*STEP);

  ASSERT_EQ(3*STEP, PlayerLayoutShownAt(LEVEL_END_PAIR, pedestal).z);
  ASSERT_EQ(3*STEP, PlayerTwoShownAt(LEVEL_END_PAIR, pedestal).z);
}
