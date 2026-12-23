#include "utest.h"
#include "pc/doublejump.h"

#define ON_FLOOR 1
#define IN_AIR   0
#define TAPPED   1
#define UNTAPPED 0
#define STANDING 0
#define FALLING  -136000 /* crash's velocity_y stepping off a ledge */
#define RISING   939200  /* and just after a jump */
#define LANDING_SOON 1
#define HIGH_UP      0

static int Take(double_jump *jump, int on_floor, int32_t velocity_y, int tapped) {
  return DoubleJumpTakeAirJump(jump, on_floor, velocity_y, tapped, HIGH_UP);
}

static int TapAboveABox(double_jump *jump) {
  return DoubleJumpTakeAirJump(jump, IN_AIR, FALLING, TAPPED, LANDING_SOON);
}

/* crash just jumped from the floor, his air jump not yet used */
static double_jump JustJumped() {
  double_jump jump = {};

  Take(&jump, ON_FLOOR, STANDING, TAPPED);
  return jump;
}

/* crash walked off a ledge frames frames ago, without jumping */
static double_jump WalkedOffFor(int frames) {
  double_jump jump = {};
  int i;

  Take(&jump, ON_FLOOR, STANDING, UNTAPPED);
  for (i = 0; i < frames; i++)
    Take(&jump, IN_AIR, FALLING, UNTAPPED);
  return jump;
}

UTEST(doublejump, a_jump_tapped_in_the_air_counts_as_on_the_floor) {
  double_jump jump = JustJumped();
  ASSERT_TRUE(Take(&jump, IN_AIR, RISING, TAPPED));
}

UTEST(doublejump, a_second_jump_tapped_in_the_air_does_not_count) {
  double_jump jump = JustJumped();
  Take(&jump, IN_AIR, RISING, TAPPED);
  ASSERT_FALSE(Take(&jump, IN_AIR, RISING, TAPPED));
}

UTEST(doublejump, landing_gives_the_air_jump_back) {
  double_jump jump = JustJumped();
  Take(&jump, IN_AIR, RISING, TAPPED);
  Take(&jump, ON_FLOOR, STANDING, TAPPED);
  ASSERT_TRUE(Take(&jump, IN_AIR, RISING, TAPPED));
}

UTEST(doublejump, a_jump_tapped_on_the_floor_is_not_an_air_jump) {
  double_jump jump = JustJumped();
  ASSERT_FALSE(Take(&jump, ON_FLOOR, STANDING, TAPPED));
}

UTEST(doublejump, a_jump_tapped_on_the_floor_keeps_the_air_jump) {
  double_jump jump = JustJumped();
  Take(&jump, ON_FLOOR, STANDING, TAPPED);
  ASSERT_TRUE(Take(&jump, IN_AIR, RISING, TAPPED));
}

UTEST(doublejump, no_air_jump_without_a_jump_tapped) {
  double_jump jump = JustJumped();
  ASSERT_FALSE(Take(&jump, IN_AIR, RISING, UNTAPPED));
}

UTEST(doublejump, a_frame_in_the_air_without_a_tap_keeps_the_air_jump) {
  double_jump jump = JustJumped();
  Take(&jump, IN_AIR, RISING, UNTAPPED);
  ASSERT_TRUE(Take(&jump, IN_AIR, RISING, TAPPED));
}

UTEST(doublejump, a_jump_just_after_walking_off_a_ledge_is_not_an_air_jump) {
  double_jump jump = WalkedOffFor(0);
  ASSERT_FALSE(Take(&jump, IN_AIR, FALLING, TAPPED));
}

UTEST(doublejump, a_jump_just_after_walking_off_a_ledge_keeps_the_air_jump) {
  double_jump jump = WalkedOffFor(0);
  Take(&jump, IN_AIR, FALLING, TAPPED);
  ASSERT_TRUE(Take(&jump, IN_AIR, RISING, TAPPED));
}

UTEST(doublejump, a_jump_5_frames_after_walking_off_a_ledge_is_not_an_air_jump) {
  double_jump jump = WalkedOffFor(4);
  ASSERT_FALSE(Take(&jump, IN_AIR, FALLING, TAPPED));
}

UTEST(doublejump, a_jump_6_frames_after_walking_off_a_ledge_is_an_air_jump) {
  double_jump jump = WalkedOffFor(5);
  ASSERT_TRUE(Take(&jump, IN_AIR, FALLING, TAPPED));
}

UTEST(doublejump, an_air_jump_that_leaves_him_falling_comes_back) {
  double_jump jump = WalkedOffFor(5);
  Take(&jump, IN_AIR, FALLING, TAPPED);
  Take(&jump, IN_AIR, FALLING, UNTAPPED);
  ASSERT_TRUE(Take(&jump, IN_AIR, FALLING, TAPPED));
}

UTEST(doublejump, a_jump_tapped_just_above_a_box_is_not_an_air_jump) {
  double_jump jump = WalkedOffFor(5);
  ASSERT_FALSE(TapAboveABox(&jump));
}

UTEST(doublejump, a_jump_tapped_just_above_a_box_keeps_the_air_jump) {
  double_jump jump = WalkedOffFor(5);
  TapAboveABox(&jump);
  ASSERT_TRUE(Take(&jump, IN_AIR, RISING, TAPPED));
}

UTEST(doublejump, an_air_jump_that_leaves_him_rising_stays_used) {
  double_jump jump = WalkedOffFor(5);
  Take(&jump, IN_AIR, FALLING, TAPPED);
  Take(&jump, IN_AIR, RISING, UNTAPPED);
  ASSERT_FALSE(Take(&jump, IN_AIR, FALLING, TAPPED));
}

#define FRAME_TICKS 34 /* a 30fps frame */
#define FALLING_FAST -939200

UTEST(doublejump, a_rising_crash_reaches_nothing_below) {
  ASSERT_EQ(0, DoubleJumpLandingReach(RISING, FRAME_TICKS));
}

UTEST(doublejump, a_slow_fall_still_reaches_the_least_distance) {
  ASSERT_EQ(DOUBLE_JUMP_LEAST_REACH, DoubleJumpLandingReach(FALLING, FRAME_TICKS));
}

UTEST(doublejump, a_fast_fall_reaches_as_far_as_he_falls_in_the_landing_frames) {
  int32_t fall_a_frame = 939200 * FRAME_TICKS / 1024;
  int32_t reach = DoubleJumpLandingReach(FALLING_FAST, FRAME_TICKS);
  ASSERT_EQ(fall_a_frame * DOUBLE_JUMP_LANDING_FRAMES, reach);
}

#define REACH 100

static bound BoundAt(int32_t x, int32_t bottom, int32_t top) {
  bound box = {};

  box.p1.x = x - 10;
  box.p1.y = bottom;
  box.p1.z = -10;
  box.p2.x = x + 10;
  box.p2.y = top;
  box.p2.z = 10;
  return box;
}

static int BoxIsUnderCrashAt(int32_t box_x, int32_t box_top) {
  bound player = BoundAt(0, 500, 700);
  bound box = BoundAt(box_x, box_top - 50, box_top);

  return DoubleJumpBoxIsUnderFeet(&player, &box, REACH);
}

UTEST(doublejump, a_box_within_reach_below_his_feet_is_under_them) {
  ASSERT_TRUE(BoxIsUnderCrashAt(0, 450));
}

UTEST(doublejump, a_box_further_below_than_the_reach_is_not_under_his_feet) {
  ASSERT_FALSE(BoxIsUnderCrashAt(0, 350));
}

UTEST(doublejump, a_box_off_to_the_side_is_not_under_his_feet) {
  ASSERT_FALSE(BoxIsUnderCrashAt(30, 450));
}

UTEST(doublejump, a_box_whose_top_is_above_his_feet_is_not_under_them) {
  ASSERT_FALSE(BoxIsUnderCrashAt(0, 550));
}
