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

  ASSERT_EQ(SLIDE_ON, slide.phase);
}

UTEST(slide, running_alone_doesnt_begin_it) {
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(Running()));
}

static slide_step FirstStepHolding(uint32_t direction) {
  slide_player player = TappingSlide();

  player.held = direction;
  return FirstStep(player);
}

UTEST(slide, r1_and_left_begins_it) {
  ASSERT_EQ(SLIDE_BEGINS, FirstStepHolding(PAD_LEFT));
}

UTEST(slide, r1_and_right_begins_it) {
  ASSERT_EQ(SLIDE_BEGINS, FirstStepHolding(PAD_RIGHT));
}

UTEST(slide, r1_and_down_begins_it) {
  ASSERT_EQ(SLIDE_BEGINS, FirstStepHolding(PAD_DOWN));
}

UTEST(slide, r1_with_no_direction_held_doesnt_begin_it) {
  slide_player player = TappingSlide();

  player.held = PAD_R1;
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(player));
}

/* r1 tapped on the last of `frames` frames off the floor */
static slide_step StepTappedOffFloorFor(int frames) {
  crash_slide slide = {};
  slide_player off_floor = Running(), tapping = TappingSlide();
  int i;

  off_floor.on_floor = 0;
  tapping.on_floor = 0;
  for (i = 1; i < frames; i++)
    SlideStep(&slide, &off_floor);
  return SlideStep(&slide, &tapping);
}

UTEST(slide, r1_over_a_dip_in_the_ground_begins_it) {
  ASSERT_EQ(SLIDE_BEGINS, StepTappedOffFloorFor(SLIDE_FLOOR_GRACE));
}

UTEST(slide, r1_off_the_floor_for_longer_doesnt_begin_it) {
  ASSERT_EQ(SLIDE_CARRIES_ON, StepTappedOffFloorFor(SLIDE_FLOOR_GRACE + 1));
}

UTEST(slide, r1_while_spinning_doesnt_begin_it) {
  slide_player player = TappingSlide();

  player.state = CRASH_GROUND_SPIN_STATE;
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(player));
}

static slide_player TappingCircle(void) {
  slide_player player = Running();

  player.tapped = PAD_CIRCLE;
  return player;
}

UTEST(slide, circle_while_running_begins_it) {
  ASSERT_EQ(SLIDE_BEGINS, FirstStep(TappingCircle()));
}

UTEST(slide, circle_with_no_direction_held_doesnt_begin_it) {
  slide_player player = TappingCircle();

  player.held = PAD_CIRCLE;
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(player));
}

UTEST(slide, it_carries_on_until_its_last_frame) {
  ASSERT_EQ(SLIDE_CARRIES_ON, StepAfter(SLIDE_FRAMES - 2, Sliding()));
}

UTEST(slide, on_the_floor_it_ends_in_a_run) {
  ASSERT_EQ(SLIDE_ENDS_RUNNING, StepAfter(SLIDE_FRAMES - 1, Sliding()));
}

/* its last frame, the last of `frames` off the floor */
static slide_step LastStepOffFloorFor(int frames) {
  crash_slide slide = SlidFor(SLIDE_FRAMES - frames);
  slide_player off_floor = Sliding();
  slide_step step = SLIDE_CARRIES_ON;
  int i;

  off_floor.on_floor = 0;
  for (i = 0; i < frames; i++)
    step = SlideStep(&slide, &off_floor);
  return step;
}

UTEST(slide, over_a_dip_in_the_ground_it_ends_in_a_run) {
  ASSERT_EQ(SLIDE_ENDS_RUNNING, LastStepOffFloorFor(SLIDE_FLOOR_GRACE));
}

UTEST(slide, off_a_ledge_it_ends_in_a_fall) {
  ASSERT_EQ(SLIDE_ENDS_FALLING, LastStepOffFloorFor(SLIDE_FLOOR_GRACE + 1));
}

UTEST(slide, it_is_off_once_ended) {
  crash_slide slide = SlidFor(SLIDE_FRAMES);

  ASSERT_EQ(SLIDE_OFF, slide.phase);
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

UTEST(slide, circle_with_no_direction_held_leaves_it_for_a_spin) {
  slide_player player = Sliding();

  player.tapped = PAD_CIRCLE;
  player.held = PAD_CIRCLE;
  ASSERT_EQ(SLIDE_SPINS, StepAfter(3, player));
}

UTEST(slide, jump_on_its_last_frame_leaves_it_for_a_jump) {
  slide_player player = Sliding();

  player.tapped = PAD_CROSS;
  ASSERT_EQ(SLIDE_JUMPS, StepAfter(SLIDE_FRAMES - 1, player));
}

UTEST(slide, square_on_its_last_frame_leaves_it_for_a_spin) {
  slide_player player = Sliding();

  player.tapped = PAD_SQUARE;
  ASSERT_EQ(SLIDE_SPINS, StepAfter(SLIDE_FRAMES - 1, player));
}

UTEST(slide, spin_with_no_spins_left_doesnt_leave_it) {
  slide_player player = Sliding();

  player.tapped = PAD_SQUARE;
  player.spins_left = 0;
  ASSERT_EQ(SLIDE_CARRIES_ON, StepAfter(3, player));
}

UTEST(slide, it_is_off_once_hes_out_of_its_state) {
  crash_slide slide = SlidFor(3);
  slide_player falling = Sliding();

  falling.state = CRASH_FALL_STATE;
  SlideStep(&slide, &falling);
  ASSERT_EQ(SLIDE_OFF, slide.phase);
}

UTEST(slide, a_second_one_begins_at_its_first_frame) {
  crash_slide slide = SlidFor(SLIDE_FRAMES);
  slide_player tapping = TappingSlide();

  SlideStep(&slide, &tapping);
  ASSERT_EQ(0, slide.frames);
}

#define FRAME_TICKS 34
#define RUN_SPEED   614400 /* crash 1's, on the ground */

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

#define SPIN_STARTED 100

static slide_player SlideSpinning(uint32_t state) {
  slide_player player = Sliding();

  player.state = state;
  player.spin_started = SPIN_STARTED;
  return player;
}

/* slid, spun out of it, and seen once in `state` */
static crash_slide SpunInto(uint32_t state) {
  crash_slide slide = SlidFor(3);
  slide_player tapping = Sliding(), spinning = SlideSpinning(state);

  tapping.tapped = PAD_SQUARE;
  SlideStep(&slide, &tapping);
  SlideStep(&slide, &spinning);
  return slide;
}

static int IsSpin(crash_slide slide) {
  return SlideIsSpin(&slide);
}

UTEST(slide, a_spin_out_of_it_is_a_slide_spin) {
  ASSERT_TRUE(IsSpin(SpunInto(CRASH_GROUND_SPIN_STATE)));
}

UTEST(slide, a_spin_from_a_run_isnt_a_slide_spin) {
  crash_slide slide = {};
  slide_player spinning = SlideSpinning(CRASH_GROUND_SPIN_STATE);

  SlideStep(&slide, &spinning);
  ASSERT_FALSE(SlideIsSpin(&slide));
}

UTEST(slide, a_slide_spin_carries_on_while_its_charge_is_taken) {
  ASSERT_TRUE(IsSpin(SpunInto(CRASH_SPIN_CHARGE_STATE)));
}

UTEST(slide, a_slide_spin_carries_on_off_a_ledge) {
  ASSERT_TRUE(IsSpin(SpunInto(CRASH_AIR_SPIN_STATE)));
}

UTEST(slide, a_slide_spin_carries_on_as_it_winds_down) {
  ASSERT_TRUE(IsSpin(SpunInto(CRASH_GROUND_SPIN_END_STATE)));
}

UTEST(slide, a_slide_spin_ends_once_hes_running) {
  ASSERT_FALSE(IsSpin(SpunInto(CRASH_RUN_STATE)));
}

UTEST(slide, a_slide_spin_carries_on_in_the_air_as_it_winds_down) {
  ASSERT_TRUE(IsSpin(SpunInto(CRASH_AIR_SPIN_END_STATE)));
}

/* his gool code notes when a spin started only once it's past taking its charge */
UTEST(slide, a_slide_spin_carries_on_once_its_charge_is_taken) {
  crash_slide slide = SlidFor(3);
  slide_player tapping = Sliding(), charging = SlideSpinning(CRASH_SPIN_CHARGE_STATE);
  slide_player spinning = SlideSpinning(CRASH_GROUND_SPIN_STATE);

  tapping.tapped = PAD_SQUARE;
  charging.spin_started = 0;
  SlideStep(&slide, &tapping);
  SlideStep(&slide, &charging);
  SlideStep(&slide, &spinning);
  SlideStep(&slide, &spinning);
  ASSERT_TRUE(SlideIsSpin(&slide));
}

UTEST(slide, a_spin_after_a_slide_spin_isnt_one) {
  crash_slide slide = SpunInto(CRASH_GROUND_SPIN_STATE);
  slide_player next = SlideSpinning(CRASH_GROUND_SPIN_STATE);

  next.spin_started = SPIN_STARTED + 1;
  SlideStep(&slide, &next);
  ASSERT_FALSE(SlideIsSpin(&slide));
}

UTEST(slide, a_slide_spin_let_go_keeps_the_slides_speed) {
  ASSERT_EQ(SLIDE_SPEED_MAX, SlideSpinSpeed(SLIDE_SPEED_MAX, SLIDE_LET_GO, FRAME_TICKS));
}

UTEST(slide, a_slide_spin_steered_speeds_up) {
  ASSERT_EQ(500000 + SLIDE_SPIN_ACCEL * FRAME_TICKS / 1024, SlideSpinSpeed(500000, SLIDE_STEERED, FRAME_TICKS));
}

UTEST(slide, a_slide_spin_steered_is_no_faster_than_any_spin) {
  ASSERT_EQ(SLIDE_SPIN_SPEED_MAX, SlideSpinSpeed(SLIDE_SPEED_MAX, SLIDE_STEERED, FRAME_TICKS));
}

UTEST(slide, a_slide_spin_held_back_slows_down) {
  ASSERT_EQ(500000 - SLIDE_SPIN_DECEL * FRAME_TICKS / 1024, SlideSpinSpeed(500000, SLIDE_HELD_BACK, FRAME_TICKS));
}

UTEST(slide, a_slide_spin_held_back_slows_no_further_than_a_stop) {
  ASSERT_EQ(0, SlideSpinSpeed(1, SLIDE_HELD_BACK, FRAME_TICKS));
}

/* r1 tapped `frames` frames into it, then `last` on its last frame */
static slide_step LastStepHavingTapped(int frames, slide_player last) {
  crash_slide slide = SlidFor(frames);
  slide_player tapping = Sliding(), sliding = Sliding();
  int i;

  tapping.tapped = PAD_R1;
  SlideStep(&slide, &tapping);
  for (i = frames + 1; i < SLIDE_FRAMES - 1; i++)
    SlideStep(&slide, &sliding);
  return SlideStep(&slide, &last);
}

UTEST(slide, r1_during_it_begins_another_as_it_ends) {
  ASSERT_EQ(SLIDE_BEGINS, LastStepHavingTapped(3, Sliding()));
}

UTEST(slide, circle_on_its_last_frame_begins_another) {
  slide_player player = Sliding();

  player.tapped = PAD_CIRCLE;
  ASSERT_EQ(SLIDE_BEGINS, StepAfter(SLIDE_FRAMES - 1, player));
}

UTEST(slide, r1_on_its_last_frame_begins_another) {
  slide_player player = Sliding();

  player.tapped = PAD_R1;
  ASSERT_EQ(SLIDE_BEGINS, StepAfter(SLIDE_FRAMES - 1, player));
}

UTEST(slide, r1_during_it_doesnt_cut_it_short) {
  slide_player player = Sliding();

  player.tapped = PAD_R1;
  ASSERT_EQ(SLIDE_CARRIES_ON, StepAfter(3, player));
}

UTEST(slide, r1_during_it_with_no_direction_held_at_its_end_ends_it) {
  slide_player player = Sliding();

  player.held = 0;
  ASSERT_EQ(SLIDE_ENDS_RUNNING, LastStepHavingTapped(3, player));
}

UTEST(slide, r1_during_one_over_a_dip_in_the_ground_begins_another) {
  slide_player player = Sliding();

  player.on_floor = 0;
  ASSERT_EQ(SLIDE_BEGINS, LastStepHavingTapped(3, player));
}

UTEST(slide, r1_during_one_off_a_ledge_ends_it_in_a_fall) {
  crash_slide slide = SlidFor(0);
  slide_player player = Sliding();
  slide_step step = SLIDE_CARRIES_ON;
  int i;

  player.on_floor = 0;
  for (i = 0; i < SLIDE_FRAMES; i++) {
    player.tapped = i == 3 ? PAD_R1 : 0;
    step = SlideStep(&slide, &player);
  }
  ASSERT_EQ(SLIDE_ENDS_FALLING, step);
}

UTEST(slide, r1_during_it_then_jump_on_its_last_frame_leaves_it_for_a_jump) {
  slide_player player = Sliding();

  player.tapped = PAD_CROSS;
  ASSERT_EQ(SLIDE_JUMPS, LastStepHavingTapped(3, player));
}

UTEST(slide, r1_during_it_begins_only_one_more) {
  crash_slide slide = SlidFor(3);
  slide_player tapping = Sliding(), sliding = Sliding();
  slide_step step = SLIDE_CARRIES_ON;
  int i;

  tapping.tapped = PAD_R1;
  SlideStep(&slide, &tapping);
  for (i = 4; i < 2 * SLIDE_FRAMES; i++)
    step = SlideStep(&slide, &sliding);
  ASSERT_EQ(SLIDE_ENDS_RUNNING, step);
}

static slide_player InState(uint32_t state, uint32_t tapped) {
  slide_player player = Running();

  player.state = state;
  player.tapped = tapped;
  return player;
}

/* r1 tapped in the spin, then `next` */
static slide_step StepHavingTappedInASpin(slide_player next) {
  crash_slide slide = {};
  slide_player spinning = InState(CRASH_GROUND_SPIN_STATE, PAD_R1);

  SlideStep(&slide, &spinning);
  return SlideStep(&slide, &next);
}

UTEST(slide, r1_as_a_spin_winds_down_begins_it) {
  ASSERT_EQ(SLIDE_BEGINS, FirstStep(InState(CRASH_GROUND_SPIN_END_STATE, PAD_R1)));
}

UTEST(slide, r1_as_a_spins_charge_is_taken_begins_it_as_the_spin_winds_down) {
  crash_slide slide = {};
  slide_player charging = InState(CRASH_SPIN_CHARGE_STATE, PAD_R1);
  slide_player winding_down = InState(CRASH_GROUND_SPIN_END_STATE, 0);

  SlideStep(&slide, &charging);
  ASSERT_EQ(SLIDE_BEGINS, SlideStep(&slide, &winding_down));
}

UTEST(slide, r1_during_a_spin_begins_it_as_the_spin_winds_down) {
  ASSERT_EQ(SLIDE_BEGINS, StepHavingTappedInASpin(InState(CRASH_GROUND_SPIN_END_STATE, 0)));
}

/* r1 tapped in a spin that winds down `frames` frames later */
static slide_step StepAsASpinWindsDownAfter(int frames) {
  crash_slide slide = {};
  slide_player tapping = InState(CRASH_GROUND_SPIN_STATE, PAD_R1), spinning = InState(CRASH_GROUND_SPIN_STATE, 0);
  slide_player winding_down = InState(CRASH_GROUND_SPIN_END_STATE, 0);
  int i;

  SlideStep(&slide, &tapping);
  for (i = 1; i < frames; i++)
    SlideStep(&slide, &spinning);
  return SlideStep(&slide, &winding_down);
}

UTEST(slide, r1_is_kept_for_the_length_of_a_spin) {
  ASSERT_EQ(SLIDE_BEGINS, StepAsASpinWindsDownAfter(SLIDE_TAP_FRAMES));
}

UTEST(slide, r1_is_kept_no_longer_than_that) {
  ASSERT_EQ(SLIDE_CARRIES_ON, StepAsASpinWindsDownAfter(SLIDE_TAP_FRAMES + 1));
}

UTEST(slide, r1_during_a_spin_doesnt_cut_it_short) {
  ASSERT_EQ(SLIDE_CARRIES_ON, StepHavingTappedInASpin(InState(CRASH_GROUND_SPIN_STATE, 0)));
}

UTEST(slide, a_spin_winding_down_alone_doesnt_begin_it) {
  ASSERT_EQ(SLIDE_CARRIES_ON, FirstStep(InState(CRASH_GROUND_SPIN_END_STATE, 0)));
}

UTEST(slide, r1_during_a_spin_is_forgotten_once_he_jumps) {
  crash_slide slide = {};
  slide_player spinning = InState(CRASH_GROUND_SPIN_STATE, PAD_R1);
  slide_player jumping = InState(CRASH_JUMP_STATE, 0), running = Running();

  SlideStep(&slide, &spinning);
  SlideStep(&slide, &jumping);
  ASSERT_EQ(SLIDE_CARRIES_ON, SlideStep(&slide, &running));
}

UTEST(slide, r1_before_a_spin_out_of_it_doesnt_begin_another) {
  crash_slide slide = SlidFor(3);
  slide_player tapping = Sliding(), spinning = Sliding(), winding_down = InState(CRASH_GROUND_SPIN_END_STATE, 0);

  tapping.tapped = PAD_R1;
  spinning.tapped = PAD_SQUARE;
  SlideStep(&slide, &tapping);
  SlideStep(&slide, &spinning);
  ASSERT_EQ(SLIDE_CARRIES_ON, SlideStep(&slide, &winding_down));
}

UTEST(slide, a_slide_out_of_a_slide_spin_isnt_a_slide_spin) {
  crash_slide slide = SpunInto(CRASH_GROUND_SPIN_STATE);
  slide_player tapping = SlideSpinning(CRASH_GROUND_SPIN_END_STATE);

  tapping.tapped = PAD_R1;
  SlideStep(&slide, &tapping);
  ASSERT_FALSE(SlideIsSpin(&slide));
}

static slide_player Rising(uint32_t state) {
  slide_player player = InState(state, 0);

  player.on_floor = 0;
  player.is_rising = 1;
  player.held = PAD_UP | PAD_CROSS;
  return player;
}

/* slid, jumped out of it, and seen once as `next` */
static crash_slide JumpedOutThen(slide_player next) {
  crash_slide slide = SlidFor(3);
  slide_player jumping = Sliding();

  jumping.tapped = PAD_CROSS;
  SlideStep(&slide, &jumping);
  SlideStep(&slide, &next);
  return slide;
}

UTEST(slide, a_spin_in_a_jump_out_of_it_lifts_the_jump) {
  slide_player spinning = Rising(CRASH_AIR_SPIN_STATE);
  crash_slide slide = JumpedOutThen(spinning);

  ASSERT_TRUE(SlideLiftsJump(&slide, &spinning));
}

UTEST(slide, a_jump_out_of_it_with_no_spin_isnt_lifted) {
  slide_player jumping = Rising(CRASH_JUMP_STATE);
  crash_slide slide = JumpedOutThen(jumping);

  ASSERT_FALSE(SlideLiftsJump(&slide, &jumping));
}

UTEST(slide, the_lift_outlasts_the_spin) {
  slide_player falling_state = Rising(CRASH_FALL_STATE);
  crash_slide slide = JumpedOutThen(Rising(CRASH_AIR_SPIN_STATE));

  SlideStep(&slide, &falling_state);
  ASSERT_TRUE(SlideLiftsJump(&slide, &falling_state));
}

UTEST(slide, the_lift_needs_jump_held) {
  slide_player spinning = Rising(CRASH_AIR_SPIN_STATE);
  crash_slide slide = JumpedOutThen(spinning);

  spinning.held = PAD_UP;
  ASSERT_FALSE(SlideLiftsJump(&slide, &spinning));
}

UTEST(slide, the_lift_ends_as_he_stops_rising) {
  slide_player coming_down = Rising(CRASH_AIR_SPIN_STATE);
  crash_slide slide = JumpedOutThen(Rising(CRASH_AIR_SPIN_STATE));

  coming_down.is_rising = 0;
  SlideStep(&slide, &coming_down);
  ASSERT_FALSE(SlideLiftsJump(&slide, &coming_down));
}

UTEST(slide, a_spin_in_a_jump_from_a_run_isnt_lifted) {
  crash_slide slide = {};
  slide_player spinning = Rising(CRASH_AIR_SPIN_STATE);

  SlideStep(&slide, &spinning);
  ASSERT_FALSE(SlideLiftsJump(&slide, &spinning));
}

UTEST(slide, the_lift_is_by_the_ticks_gone) {
  ASSERT_EQ(SLIDE_SPUN_JUMP_LIFT * FRAME_TICKS / 1024, SlideJumpLift(FRAME_TICKS));
}

UTEST(slide, another_jump_in_the_air_isnt_lifted) {
  slide_player jumping_again = Rising(CRASH_JUMP_STATE);
  crash_slide slide = JumpedOutThen(Rising(CRASH_AIR_SPIN_STATE));

  jumping_again.tapped = PAD_CROSS;
  SlideStep(&slide, &jumping_again);
  ASSERT_FALSE(SlideLiftsJump(&slide, &jumping_again));
}

UTEST(slide, the_lift_ends_as_he_leaves_the_jump) {
  slide_player thrown_up = Rising(CRASH_RUN_STATE);
  crash_slide slide = JumpedOutThen(Rising(CRASH_AIR_SPIN_STATE));

  SlideStep(&slide, &thrown_up);
  ASSERT_FALSE(SlideLiftsJump(&slide, &thrown_up));
}

UTEST(slide, the_lift_lasts_through_the_end_of_the_jump) {
  slide_player slowing = Rising(CRASH_JUMP_FALL_STATE);
  crash_slide slide = JumpedOutThen(Rising(CRASH_AIR_SPIN_STATE));

  SlideStep(&slide, &slowing);
  ASSERT_TRUE(SlideLiftsJump(&slide, &slowing));
}
