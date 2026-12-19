#include "utest.h"
#include "pc/doublejump.h"

#define ON_FLOOR 1
#define IN_AIR   0
#define TAPPED   1
#define UNTAPPED 0

/* crash just off the floor, his air jump not yet used */
static double_jump OffTheFloor() {
  double_jump jump = { 0 };

  DoubleJumpCountsAsFloor(&jump, ON_FLOOR, UNTAPPED);
  return jump;
}

UTEST(doublejump, a_jump_tapped_in_the_air_counts_as_on_the_floor) {
  double_jump jump = OffTheFloor();
  ASSERT_TRUE(DoubleJumpCountsAsFloor(&jump, IN_AIR, TAPPED));
}

UTEST(doublejump, a_second_jump_tapped_in_the_air_does_not_count) {
  double_jump jump = OffTheFloor();
  DoubleJumpCountsAsFloor(&jump, IN_AIR, TAPPED);
  ASSERT_FALSE(DoubleJumpCountsAsFloor(&jump, IN_AIR, TAPPED));
}

UTEST(doublejump, landing_gives_the_air_jump_back) {
  double_jump jump = OffTheFloor();
  DoubleJumpCountsAsFloor(&jump, IN_AIR, TAPPED);
  DoubleJumpCountsAsFloor(&jump, ON_FLOOR, UNTAPPED);
  ASSERT_TRUE(DoubleJumpCountsAsFloor(&jump, IN_AIR, TAPPED));
}

UTEST(doublejump, a_jump_tapped_on_the_floor_is_not_an_air_jump) {
  double_jump jump = OffTheFloor();
  ASSERT_FALSE(DoubleJumpCountsAsFloor(&jump, ON_FLOOR, TAPPED));
}

UTEST(doublejump, a_jump_tapped_on_the_floor_keeps_the_air_jump) {
  double_jump jump = OffTheFloor();
  DoubleJumpCountsAsFloor(&jump, ON_FLOOR, TAPPED);
  ASSERT_TRUE(DoubleJumpCountsAsFloor(&jump, IN_AIR, TAPPED));
}

UTEST(doublejump, no_air_jump_without_a_jump_tapped) {
  double_jump jump = OffTheFloor();
  ASSERT_FALSE(DoubleJumpCountsAsFloor(&jump, IN_AIR, UNTAPPED));
}

UTEST(doublejump, a_frame_in_the_air_without_a_tap_keeps_the_air_jump) {
  double_jump jump = OffTheFloor();
  DoubleJumpCountsAsFloor(&jump, IN_AIR, UNTAPPED);
  ASSERT_TRUE(DoubleJumpCountsAsFloor(&jump, IN_AIR, TAPPED));
}
