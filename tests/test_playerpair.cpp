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
  ASSERT_EQ(TITLE_PAIR_GAP, PlayerPairGap(MAIN_MENU_PAIR));
}

UTEST(playerpair, the_main_menus_pair_is_shown_right_down_and_back_from_where_its_code_puts_it) {
  vec shown;

  shown = PlayerPairShownAt(MAIN_MENU_PAIR, At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(STEP + TITLE_PAIR_RIGHT, shown.x);
  ASSERT_EQ(2*STEP - TITLE_PAIR_DOWN, shown.y);
  ASSERT_EQ(3*STEP - TITLE_PAIR_BACK, shown.z);
}

static vec PlayerTwoOnLevelEnd(vec player_one) {
  ang facing = {};
  map_trail_spot beside;

  beside = MapFollowerSpotToLeft(player_one, facing, PlayerPairGap(LEVEL_END_PAIR));
  return PlayerPairShownAt(LEVEL_END_PAIR, beside.trans);
}

UTEST(playerpair, the_level_ends_pair_is_centred_on_player_ones_pedestal) {
  vec pedestal = At(5*STEP, 0, 0);
  int32_t one_x, two_x;

  one_x = PlayerPairShownAt(LEVEL_END_PAIR, pedestal).x;
  two_x = PlayerTwoOnLevelEnd(pedestal).x;
  ASSERT_EQ(pedestal.x, (one_x + two_x) / 2);
}

UTEST(playerpair, player_two_is_left_of_player_one_on_the_level_end_screen) {
  vec pedestal = At(5*STEP, 0, 0);

  ASSERT_LT(PlayerTwoOnLevelEnd(pedestal).x, PlayerPairShownAt(LEVEL_END_PAIR, pedestal).x);
}

UTEST(playerpair, the_level_ends_pair_stands_at_the_pedestals_height) {
  vec pedestal = At(0, 2*STEP, 0);

  ASSERT_EQ(2*STEP, PlayerPairShownAt(LEVEL_END_PAIR, pedestal).y);
  ASSERT_EQ(2*STEP, PlayerTwoOnLevelEnd(pedestal).y);
}

UTEST(playerpair, the_level_ends_pair_stands_at_the_pedestals_depth) {
  vec pedestal = At(0, 0, 3*STEP);

  ASSERT_EQ(3*STEP, PlayerPairShownAt(LEVEL_END_PAIR, pedestal).z);
  ASSERT_EQ(3*STEP, PlayerTwoOnLevelEnd(pedestal).z);
}
