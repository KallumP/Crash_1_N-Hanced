#include "utest.h"
#include "pc/slide.h"
#include "pc/pad.h"
#include "pc/spin.h"

static slide_player Running(void) {
  slide_player player = {};

  player.state = CRASH_RUN_STATE;
  player.held = PAD_UP;
  player.on_floor = 1;
  player.spins_left = 1;
  return player;
}

static slide_player TappingSlide(void) {
  slide_player player = Running();

  player.tapped = PAD_R1;
  return player;
}

static slide_player Sliding(void) {
  slide_player player = Running();

  player.state = CRASH_GROUND_SPIN_STATE;
  return player;
}

/* begun, then carried on for `frames` frames */
static crash_slide SlidFor(int frames) {
  crash_slide slide = {};
  slide_player tapping = TappingSlide(), sliding = Sliding();
  int i;

  SlideStep(&slide, &tapping);
  for (i = 0; i < frames; i++)
    SlideStep(&slide, &sliding);
  return slide;
}

static slide_step StepAfter(int frames, slide_player player) {
  crash_slide slide = SlidFor(frames);

  return SlideStep(&slide, &player);
}

static slide_step FirstStep(slide_player player) {
  crash_slide slide = {};

  return SlideStep(&slide, &player);
}

UTEST(slide, r1_while_running_begins_it) {
  ASSERT_EQ(SLIDE_BEGINS, FirstStep(TappingSlide()));
}

UTEST(slide, r1_and_a_direction_from_standing_begins_it) {
  slide_player player = TappingSlide();

  player.state = CRASH_STAND_STATE;
  ASSERT_EQ(SLIDE_BEGINS, FirstStep(player));
}

UTEST(slide, it_is_on_once_begun) {
  crash_slide slide = SlidFor(0);

  ASSERT_TRUE(slide.is_on);
}

UTEST(slide, running_alone_doesnt_begin_it) {
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(Running()));
}

UTEST(slide, r1_with_no_direction_held_doesnt_begin_it) {
  slide_player player = TappingSlide();

  player.held = PAD_R1;
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(player));
}

UTEST(slide, r1_in_the_air_doesnt_begin_it) {
  slide_player player = TappingSlide();

  player.on_floor = 0;
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(player));
}

UTEST(slide, r1_while_spinning_doesnt_begin_it) {
  slide_player player = TappingSlide();

  player.state = CRASH_GROUND_SPIN_STATE;
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(player));
}

UTEST(slide, circle_doesnt_begin_it) {
  slide_player player = TappingSlide();

  player.tapped = PAD_CIRCLE;
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(player));
}

UTEST(slide, it_carries_on_until_its_last_frame) {
  ASSERT_EQ(SLIDE_CARRIES_ON, StepAfter(SLIDE_FRAMES - 2, Sliding()));
}

UTEST(slide, on_the_floor_it_ends_in_a_run) {
  ASSERT_EQ(SLIDE_ENDS_RUNNING, StepAfter(SLIDE_FRAMES - 1, Sliding()));
}

UTEST(slide, off_a_ledge_it_ends_in_a_fall) {
  slide_player player = Sliding();

  player.on_floor = 0;
  ASSERT_EQ(SLIDE_ENDS_FALLING, StepAfter(SLIDE_FRAMES - 1, player));
}

UTEST(slide, it_is_off_once_ended) {
  crash_slide slide = SlidFor(SLIDE_FRAMES);

  ASSERT_FALSE(slide.is_on);
}

UTEST(slide, jump_leaves_it_for_a_jump) {
  slide_player player = Sliding();

  player.tapped = PAD_CROSS;
  ASSERT_EQ(SLIDE_JUMPS, StepAfter(3, player));
}

UTEST(slide, jump_off_the_floor_doesnt_leave_it) {
  slide_player player = Sliding();

  player.tapped = PAD_CROSS;
  player.on_floor = 0;
  ASSERT_EQ(SLIDE_CARRIES_ON, StepAfter(3, player));
}

UTEST(slide, square_leaves_it_for_a_spin) {
  slide_player player = Sliding();

  player.tapped = PAD_SQUARE;
  ASSERT_EQ(SLIDE_SPINS, StepAfter(3, player));
}

UTEST(slide, circle_leaves_it_for_a_spin) {
  slide_player player = Sliding();

  player.tapped = PAD_CIRCLE;
  ASSERT_EQ(SLIDE_SPINS, StepAfter(3, player));
}

UTEST(slide, spin_with_no_spins_left_doesnt_leave_it) {
  slide_player player = Sliding();

  player.tapped = PAD_SQUARE;
  player.spins_left = 0;
  ASSERT_EQ(SLIDE_CARRIES_ON, StepAfter(3, player));
}

UTEST(slide, dying_puts_it_off) {
  crash_slide slide = SlidFor(3);
  slide_player dying = Sliding();

  dying.state = 23;
  SlideStep(&slide, &dying);
  ASSERT_FALSE(slide.is_on);
}

UTEST(slide, a_second_one_lasts_as_long_as_the_first) {
  crash_slide slide = SlidFor(SLIDE_FRAMES);
  slide_player tapping = TappingSlide();

  SlideStep(&slide, &tapping);
  ASSERT_EQ(0, slide.frames);
}

#define FRAME_TICKS 34
#define RUN_SPEED   819200

UTEST(slide, it_kicks_him_off_from_standing) {
  ASSERT_EQ(SLIDE_KICK, SlideKickedSpeed(0));
}

UTEST(slide, its_kick_from_a_run_stops_at_its_top_speed) {
  ASSERT_EQ(SLIDE_SPEED_MAX, SlideKickedSpeed(RUN_SPEED));
}

UTEST(slide, steered_it_speeds_up) {
  ASSERT_EQ(1000000 + SLIDE_ACCEL * FRAME_TICKS / 1024, SlideSpeed(1000000, 1, FRAME_TICKS));
}

UTEST(slide, steered_it_stops_at_its_top_speed) {
  ASSERT_EQ(SLIDE_SPEED_MAX, SlideSpeed(SLIDE_SPEED_MAX, 1, FRAME_TICKS));
}

UTEST(slide, let_go_it_slows_down) {
  ASSERT_EQ(1000000 - SLIDE_DECEL * FRAME_TICKS / 1024, SlideSpeed(1000000, 0, FRAME_TICKS));
}

UTEST(slide, let_go_it_slows_no_further_than_a_stop) {
  ASSERT_EQ(0, SlideSpeed(1, 0, FRAME_TICKS));
}
