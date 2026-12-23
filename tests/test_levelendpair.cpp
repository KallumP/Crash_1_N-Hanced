#include "utest.h"
#include "pc/levelendpair.h"

#define STEP 0x1000

static vec At(int32_t x, int32_t y, int32_t z) {
  vec at = { x, y, z };
  return at;
}

static vec PlayerTwoShownBeside(vec player_one) {
  ang facing = {};

  return LevelEndPairShownAt(LevelEndPairSpotBeside(player_one, facing).trans);
}

UTEST(levelendpair, the_pair_is_shown_as_far_each_side_of_the_middle_of_player_ones_pedestal) {
  vec middle = At(5*STEP, 0, 0);

  ASSERT_EQ(LevelEndPairShownAt(middle).x - middle.x, middle.x - PlayerTwoShownBeside(middle).x);
}

UTEST(levelendpair, player_two_is_shown_the_pairs_gap_to_player_ones_left_on_screen) {
  vec middle = At(5*STEP, 0, 0);

  ASSERT_EQ(LEVEL_END_PAIR_GAP, LevelEndPairShownAt(middle).x - PlayerTwoShownBeside(middle).x);
}

UTEST(levelendpair, the_pair_is_shown_standing_on_the_pedestal) {
  ASSERT_EQ(2*STEP, LevelEndPairShownAt(At(0, 2*STEP, 0)).y);
}
