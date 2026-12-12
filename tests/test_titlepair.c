#include "utest.h"
#include "pc/titlepair.h"

#define STEP 0x1000
#define QUARTER_TURN 0x400

static vec At(int32_t x, int32_t y, int32_t z) {
  vec at = { .x = x, .y = y, .z = z };
  return at;
}

UTEST(titlepair, player_two_stands_the_title_gap_to_player_ones_left_on_screen) {
  ang facing = { 0 };

  ASSERT_EQ(5*STEP - TITLE_PAIR_GAP, TitlePairSpotBeside(At(5*STEP, 0, 0), facing).trans.x);
}

UTEST(titlepair, player_two_stands_level_with_player_one) {
  ang facing = { 0 };
  map_trail_spot beside;

  beside = TitlePairSpotBeside(At(0, 2*STEP, 3*STEP), facing);
  ASSERT_EQ(2*STEP, beside.trans.y);
  ASSERT_EQ(3*STEP, beside.trans.z);
}

UTEST(titlepair, player_two_faces_as_player_one) {
  ang turned = { .y = QUARTER_TURN };

  ASSERT_EQ(QUARTER_TURN, TitlePairSpotBeside(At(0, 0, 0), turned).rot.y);
}

UTEST(titlepair, the_pair_is_shown_right_down_and_back_from_where_its_code_puts_it) {
  vec shown;

  shown = TitlePairShownAt(At(STEP, 2*STEP, 3*STEP));
  ASSERT_EQ(STEP + TITLE_PAIR_RIGHT, shown.x);
  ASSERT_EQ(2*STEP - TITLE_PAIR_DOWN, shown.y);
  ASSERT_EQ(3*STEP - TITLE_PAIR_BACK, shown.z);
}
