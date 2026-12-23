#include "utest.h"
#include "pc/doublejump.h"

#define ON_FLOOR 1
#define IN_AIR   0
#define TAPPED   1
#define UNTAPPED 0
#define STANDING 0
#define FALLING  -136000 /* crash's velocity_y stepping off a ledge */
#define RISING   939200  /* and just after a jump */
#define ENDING_A_RISE 136000    /* a frame of gravity before the top of a jump */
#define FASTEST_FALL  -0x2EE000 /* the game lets him fall no faster */

/* how far he is below where he started 5 frames on, a frame being 34 ticks */
#define STEPPING_OFF_A_LEDGE_REACH 67732
#define TOP_OF_A_JUMP_REACH        45154
#define ENDING_A_RISE_REACH        22577
#define FASTEST_FALL_REACH         510000
#define INT32_MIN_FALL_REACH       71711168

#define FEET            1000
#define REACH           300
#define FOOT_HALF_WIDTH 100
#define BOX_HALF_WIDTH  50
#define EDGES_TOUCH     (FOOT_HALF_WIDTH + BOX_HALF_WIDTH) /* between his middle and the box's */
#define STEP_UP         DOUBLE_JUMP_LANDING_STEP_UP

#define TNT_BOX          0
#define BASIC_BOX        2
#define ARROW_BOX        3
#define CHECKPOINT_BOX   4
#define IRON_BOX         5
#define SLATTED_BOX      6
#define SWITCH_BOX       7
#define LIFE_BOX         8
#define AKU_AKU_BOX      9
#define QUESTION_BOX     10
#define OUTLINE_BOX      13
#define IRON_ARROW_BOX   15
#define IRON_OUTLINE_BOX 19
#define NOT_A_BOX_TYPE   (GOOL_BOX_TYPE + 1)

static int Take(double_jump *jump, int on_floor, int32_t velocity_y, int tapped) {
  return DoubleJumpTakeAirJump(jump, on_floor, velocity_y, tapped);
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

UTEST(doublejump, an_air_jump_that_leaves_him_rising_stays_used) {
  double_jump jump = WalkedOffFor(5);
  Take(&jump, IN_AIR, FALLING, TAPPED);
  Take(&jump, IN_AIR, RISING, UNTAPPED);
  ASSERT_FALSE(Take(&jump, IN_AIR, FALLING, TAPPED));
}

UTEST(doublejump, a_crash_stepping_off_a_ledge_reaches_5_frames_of_fall_below) {
  ASSERT_EQ(STEPPING_OFF_A_LEDGE_REACH, DoubleJumpLandingReach(FALLING));
}

UTEST(doublejump, a_crash_at_the_top_of_his_jump_reaches_5_frames_of_fall_below) {
  ASSERT_EQ(TOP_OF_A_JUMP_REACH, DoubleJumpLandingReach(STANDING));
}

UTEST(doublejump, a_crash_ending_his_rise_reaches_as_far_as_he_is_below_5_frames_on) {
  ASSERT_EQ(ENDING_A_RISE_REACH, DoubleJumpLandingReach(ENDING_A_RISE));
}

UTEST(doublejump, a_crash_still_higher_5_frames_on_reaches_nothing_below) {
  ASSERT_EQ(0, DoubleJumpLandingReach(RISING));
}

UTEST(doublejump, a_crash_at_his_fastest_fall_reaches_5_frames_of_it_below) {
  ASSERT_EQ(FASTEST_FALL_REACH, DoubleJumpLandingReach(FASTEST_FALL));
}

UTEST(doublejump, the_fastest_fall_a_velocity_can_hold_slows_to_his_fastest_after_a_frame) {
  ASSERT_EQ(INT32_MIN_FALL_REACH, DoubleJumpLandingReach(INT32_MIN));
}

UTEST(doublejump, the_fastest_rise_a_velocity_can_hold_reaches_nothing_below) {
  ASSERT_EQ(0, DoubleJumpLandingReach(INT32_MAX));
}

static bound SquareAt(int32_t x, int32_t z, int32_t half_width) {
  bound square = {};

  square.p1.x = x - half_width;
  square.p1.z = z - half_width;
  square.p2.x = x + half_width;
  square.p2.z = z + half_width;
  return square;
}

static int BoxIsUnderFeet(int32_t box_x, int32_t box_z, int32_t box_top) {
  bound footprint = SquareAt(0, 0, FOOT_HALF_WIDTH);
  bound box = SquareAt(box_x, box_z, BOX_HALF_WIDTH);

  footprint.p1.y = FEET;
  box.p2.y = box_top;
  return DoubleJumpBoxIsUnderFeet(&footprint, &box, REACH);
}

UTEST(doublejump, a_box_with_its_top_at_his_feet_is_under_them) {
  ASSERT_TRUE(BoxIsUnderFeet(0, 0, FEET));
}

UTEST(doublejump, a_box_with_its_top_as_far_below_as_the_reach_is_under_his_feet) {
  ASSERT_TRUE(BoxIsUnderFeet(0, 0, FEET - REACH));
}

UTEST(doublejump, a_box_with_its_top_just_past_the_reach_is_not_under_his_feet) {
  ASSERT_FALSE(BoxIsUnderFeet(0, 0, FEET - REACH - 1));
}

UTEST(doublejump, a_box_with_its_top_as_far_above_his_feet_as_he_steps_up_is_under_them) {
  ASSERT_TRUE(BoxIsUnderFeet(0, 0, FEET + STEP_UP));
}

UTEST(doublejump, a_box_with_its_top_too_far_above_his_feet_to_step_up_is_not_under_them) {
  ASSERT_FALSE(BoxIsUnderFeet(0, 0, FEET + STEP_UP + 1));
}

UTEST(doublejump, a_box_touching_his_footprint_from_lower_x_is_under_his_feet) {
  ASSERT_TRUE(BoxIsUnderFeet(-EDGES_TOUCH, 0, FEET));
}

UTEST(doublejump, a_box_just_clear_of_his_footprint_on_lower_x_is_not_under_his_feet) {
  ASSERT_FALSE(BoxIsUnderFeet(-EDGES_TOUCH - 1, 0, FEET));
}

UTEST(doublejump, a_box_touching_his_footprint_from_higher_x_is_not_under_his_feet) {
  ASSERT_FALSE(BoxIsUnderFeet(EDGES_TOUCH, 0, FEET));
}

UTEST(doublejump, a_box_just_inside_his_footprint_on_higher_x_is_under_his_feet) {
  ASSERT_TRUE(BoxIsUnderFeet(EDGES_TOUCH - 1, 0, FEET));
}

UTEST(doublejump, a_box_touching_his_footprint_from_lower_z_is_under_his_feet) {
  ASSERT_TRUE(BoxIsUnderFeet(0, -EDGES_TOUCH, FEET));
}

UTEST(doublejump, a_box_just_clear_of_his_footprint_on_lower_z_is_not_under_his_feet) {
  ASSERT_FALSE(BoxIsUnderFeet(0, -EDGES_TOUCH - 1, FEET));
}

UTEST(doublejump, a_box_touching_his_footprint_from_higher_z_is_not_under_his_feet) {
  ASSERT_FALSE(BoxIsUnderFeet(0, EDGES_TOUCH, FEET));
}

UTEST(doublejump, a_box_just_inside_his_footprint_on_higher_z_is_under_his_feet) {
  ASSERT_TRUE(BoxIsUnderFeet(0, EDGES_TOUCH - 1, FEET));
}

UTEST(doublejump, a_basic_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, BASIC_BOX));
}

UTEST(doublejump, an_arrow_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, ARROW_BOX));
}

UTEST(doublejump, a_checkpoint_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, CHECKPOINT_BOX));
}

UTEST(doublejump, a_slatted_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, SLATTED_BOX));
}

UTEST(doublejump, a_life_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, LIFE_BOX));
}

UTEST(doublejump, an_aku_aku_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, AKU_AKU_BOX));
}

UTEST(doublejump, a_question_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, QUESTION_BOX));
}

UTEST(doublejump, a_tnt_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, TNT_BOX));
}

UTEST(doublejump, an_iron_arrow_box_bounces_him) {
  ASSERT_TRUE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, IRON_ARROW_BOX));
}

UTEST(doublejump, an_iron_box_does_not_bounce_him) {
  ASSERT_FALSE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, IRON_BOX));
}

UTEST(doublejump, a_switch_box_does_not_bounce_him) {
  ASSERT_FALSE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, SWITCH_BOX));
}

UTEST(doublejump, an_outline_box_does_not_bounce_him) {
  ASSERT_FALSE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, OUTLINE_BOX));
}

UTEST(doublejump, an_iron_outline_box_does_not_bounce_him) {
  ASSERT_FALSE(DoubleJumpBoxBouncesHim(GOOL_BOX_TYPE, IRON_OUTLINE_BOX));
}

UTEST(doublejump, an_object_that_is_not_a_box_does_not_bounce_him) {
  ASSERT_FALSE(DoubleJumpBoxBouncesHim(NOT_A_BOX_TYPE, BASIC_BOX));
}
