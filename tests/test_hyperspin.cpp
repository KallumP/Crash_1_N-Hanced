#include "utest.h"
#include "pc/hyperspin.h"

static void Wait(hyper_spin *hyper, int frames) {
  int i;

  for (i = 0; i < frames; i++)
    HyperSpinUpdate(hyper, 0);
}

/* a run of `taps` taps, each `gap` frames after the one before */
static hyper_spin TappedEvery(int gap, int taps) {
  hyper_spin hyper = {};
  int i;

  for (i = 0; i < taps; i++) {
    if (i > 0)
      Wait(&hyper, gap - 1);
    HyperSpinUpdate(&hyper, 1);
  }
  return hyper;
}

static hyper_spin SwitchedOn(void) {
  return TappedEvery(2, HYPER_SPIN_TAPS);
}

/* the tap that switches it on also builds one frame of speed */
#define FRAMES_OF_SPEED_FROM_SWITCHING_ON 1

UTEST(hyperspin, starts_off) {
  hyper_spin hyper = {};
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, close_taps_switch_it_on) {
  hyper_spin hyper = TappedEvery(2, HYPER_SPIN_TAPS);
  ASSERT_TRUE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, one_tap_too_few_leaves_it_off) {
  hyper_spin hyper = TappedEvery(2, HYPER_SPIN_TAPS - 1);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, taps_the_longest_gap_apart_switch_it_on) {
  hyper_spin hyper = TappedEvery(HYPER_SPIN_TAP_GAP, HYPER_SPIN_TAPS);
  ASSERT_TRUE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, taps_one_frame_past_the_longest_gap_leave_it_off) {
  hyper_spin hyper = TappedEvery(HYPER_SPIN_TAP_GAP + 1, HYPER_SPIN_TAPS);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, taps_on_every_frame_switch_it_on) {
  hyper_spin hyper = TappedEvery(1, HYPER_SPIN_TAPS);
  ASSERT_TRUE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, it_stays_on_for_the_longest_gap_without_a_tap) {
  hyper_spin hyper = SwitchedOn();
  Wait(&hyper, HYPER_SPIN_TAP_GAP);
  ASSERT_TRUE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, a_frame_past_the_longest_gap_without_a_tap_switches_it_off) {
  hyper_spin hyper = SwitchedOn();
  Wait(&hyper, HYPER_SPIN_TAP_GAP + 1);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, a_tap_after_it_switches_off_does_not_switch_it_on) {
  hyper_spin hyper = SwitchedOn();
  Wait(&hyper, HYPER_SPIN_TAP_GAP + 1);
  HyperSpinUpdate(&hyper, 1);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, a_frame_count_at_the_biggest_number_switches_it_off) {
  hyper_spin hyper = SwitchedOn();
  hyper.frames_since_tap = 0x7FFFFFFF;
  HyperSpinUpdate(&hyper, 0);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, a_tap_on_a_tap_count_at_the_biggest_number_keeps_it_on) {
  hyper_spin hyper = SwitchedOn();
  hyper.taps_in_a_row = 0x7FFFFFFF;
  HyperSpinUpdate(&hyper, 1);
  ASSERT_TRUE(HyperSpinIsOn(&hyper));
}

/* a tap every other frame for `frames` frames, ending on a tap */
static void KeepTapping(hyper_spin *hyper, int frames) {
  int i;

  for (i = 0; i < frames; i++)
    HyperSpinUpdate(hyper, (frames - 1 - i) % 2 == 0);
}

#define FRAMES_TO_TOP_SPEED    (HYPER_SPIN_EXTRA_SPEED_MAX / HYPER_SPIN_SPEED_STEP)
#define FRAMES_TO_NORMAL_SPEED (HYPER_SPIN_EXTRA_SPEED_MAX / HYPER_SPIN_SPEED_DROP)

UTEST(hyperspin, his_speed_starts_normal) {
  hyper_spin hyper = {};
  ASSERT_EQ(HYPER_SPIN_SPEED_NORMAL, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, his_speed_stays_normal_while_it_is_off) {
  hyper_spin hyper = TappedEvery(2, HYPER_SPIN_TAPS - 1);
  ASSERT_EQ(HYPER_SPIN_SPEED_NORMAL, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, the_frame_it_switches_on_his_speed_builds_one_step) {
  hyper_spin hyper = SwitchedOn();
  ASSERT_EQ(HYPER_SPIN_SPEED_NORMAL + HYPER_SPIN_SPEED_STEP, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, his_speed_reaches_the_top_while_it_stays_on) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED);
  ASSERT_EQ(HYPER_SPIN_SPEED_MAX, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, his_speed_goes_no_higher_than_the_top) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED * 4);
  ASSERT_EQ(HYPER_SPIN_SPEED_MAX, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, his_speed_falls_the_frame_it_switches_off) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED * 2);
  HyperSpinUpdate(&hyper, 1);
  Wait(&hyper, HYPER_SPIN_TAP_GAP + 1);
  ASSERT_EQ(HYPER_SPIN_SPEED_MAX - HYPER_SPIN_SPEED_DROP, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, his_speed_falls_back_to_normal_once_it_is_off) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED * 2);
  Wait(&hyper, HYPER_SPIN_TAP_GAP + FRAMES_TO_NORMAL_SPEED);
  ASSERT_EQ(HYPER_SPIN_SPEED_NORMAL, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, his_speed_falls_no_lower_than_normal) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED * 2);
  Wait(&hyper, HYPER_SPIN_TAP_GAP + FRAMES_TO_NORMAL_SPEED * 4);
  ASSERT_EQ(HYPER_SPIN_SPEED_NORMAL, HyperSpinSpeedScale(&hyper));
}

UTEST(hyperspin, a_speed_at_normal_speed_is_left_as_it_is) {
  hyper_spin hyper = {};
  ASSERT_EQ(1000, HyperSpinScaleSpeed(&hyper, 1000));
}

UTEST(hyperspin, a_speed_at_top_speed_is_doubled) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED);
  ASSERT_EQ(2000, HyperSpinScaleSpeed(&hyper, 1000));
}

UTEST(hyperspin, a_speed_of_zero_stays_zero) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED);
  ASSERT_EQ(0, HyperSpinScaleSpeed(&hyper, 0));
}

UTEST(hyperspin, the_biggest_speed_at_top_speed_stays_the_biggest) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED);
  ASSERT_EQ(0x7FFFFFFF, HyperSpinScaleSpeed(&hyper, 0x7FFFFFFF));
}

UTEST(hyperspin, he_does_not_tilt_at_normal_speed) {
  hyper_spin hyper = {};
  ASSERT_EQ(0, HyperSpinTilt(&hyper));
}

UTEST(hyperspin, he_tilts_all_the_way_at_top_speed) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED);
  ASSERT_EQ(HYPER_SPIN_TILT_MAX, HyperSpinTilt(&hyper));
}

UTEST(hyperspin, he_tilts_half_way_at_half_the_extra_speed) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED / 2 - FRAMES_OF_SPEED_FROM_SWITCHING_ON);
  ASSERT_EQ(HYPER_SPIN_TILT_MAX / 2, HyperSpinTilt(&hyper));
}

/* hyper spin on, with crash last seen in state */
static hyper_spin OnWithCrashIn(uint32_t state) {
  hyper_spin hyper = SwitchedOn();
  HyperSpinSeeState(&hyper, state);
  return hyper;
}

UTEST(hyperspin, a_ground_spin_running_into_its_end_has_ended) {
  hyper_spin hyper = OnWithCrashIn(CRASH_GROUND_SPIN_STATE);
  ASSERT_EQ(1, HyperSpinSpinEnded(&hyper, CRASH_GROUND_SPIN_END_STATE));
}

UTEST(hyperspin, an_air_spin_running_into_a_fall_has_ended) {
  hyper_spin hyper = OnWithCrashIn(CRASH_AIR_SPIN_STATE);
  ASSERT_EQ(1, HyperSpinSpinEnded(&hyper, CRASH_FALL_STATE));
}

UTEST(hyperspin, a_spin_going_on_has_not_ended) {
  hyper_spin hyper = OnWithCrashIn(CRASH_GROUND_SPIN_STATE);
  ASSERT_EQ(0, HyperSpinSpinEnded(&hyper, CRASH_GROUND_SPIN_STATE));
}

UTEST(hyperspin, a_ground_spin_into_a_fall_has_not_ended) {
  hyper_spin hyper = OnWithCrashIn(CRASH_GROUND_SPIN_STATE);
  ASSERT_EQ(0, HyperSpinSpinEnded(&hyper, CRASH_FALL_STATE));
}

UTEST(hyperspin, a_spin_running_into_its_end_while_it_is_off_has_not_ended) {
  hyper_spin hyper = {};
  HyperSpinSeeState(&hyper, CRASH_GROUND_SPIN_STATE);
  ASSERT_EQ(0, HyperSpinSpinEnded(&hyper, CRASH_GROUND_SPIN_END_STATE));
}

UTEST(hyperspin, an_air_spin_running_into_the_ground_spins_end_has_not_ended) {
  hyper_spin hyper = OnWithCrashIn(CRASH_AIR_SPIN_STATE);
  ASSERT_EQ(0, HyperSpinSpinEnded(&hyper, CRASH_GROUND_SPIN_END_STATE));
}

UTEST(hyperspin, a_spin_running_into_its_end_the_frame_it_switches_on_has_ended) {
  hyper_spin hyper = TappedEvery(2, HYPER_SPIN_TAPS - 1);
  HyperSpinSeeState(&hyper, CRASH_GROUND_SPIN_STATE);
  HyperSpinUpdate(&hyper, 1);
  ASSERT_EQ(1, HyperSpinSpinEnded(&hyper, CRASH_GROUND_SPIN_END_STATE));
}

UTEST(hyperspin, a_spin_running_into_its_end_the_frame_it_switches_off_has_not_ended) {
  hyper_spin hyper = OnWithCrashIn(CRASH_GROUND_SPIN_STATE);
  Wait(&hyper, HYPER_SPIN_TAP_GAP + 1);
  ASSERT_EQ(0, HyperSpinSpinEnded(&hyper, CRASH_GROUND_SPIN_END_STATE));
}

static hyper_spin AtTopSpeed(void) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED);
  return hyper;
}

UTEST(hyperspin, he_glows_fully_at_hyper_spins_top_speed) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(HYPER_SPIN_GLOW_MAX, HyperSpinGlow(&hyper, HYPER_SPIN_FASTEST_SPIN));
}

UTEST(hyperspin, he_glows_half_as_much_at_half_of_hyper_spins_top_speed) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(HYPER_SPIN_GLOW_MAX / 2, HyperSpinGlow(&hyper, HYPER_SPIN_FASTEST_SPIN / 2));
}

UTEST(hyperspin, he_does_not_glow_standing_still) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(0, HyperSpinGlow(&hyper, 0));
}

UTEST(hyperspin, he_does_not_glow_at_a_speed_below_zero) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(0, HyperSpinGlow(&hyper, -HYPER_SPIN_FASTEST_SPIN));
}

UTEST(hyperspin, he_glows_no_more_than_fully_past_hyper_spins_top_speed) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(HYPER_SPIN_GLOW_MAX, HyperSpinGlow(&hyper, HYPER_SPIN_FASTEST_SPIN * 2));
}

UTEST(hyperspin, he_glows_fully_at_the_biggest_speed) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(HYPER_SPIN_GLOW_MAX, HyperSpinGlow(&hyper, 0x7FFFFFFF));
}

UTEST(hyperspin, he_does_not_glow_while_it_is_not_speeding_him_up) {
  hyper_spin hyper = {};
  ASSERT_EQ(0, HyperSpinGlow(&hyper, HYPER_SPIN_FASTEST_SPIN));
}


UTEST(hyperspin, he_barely_glows_the_frame_it_switches_on) {
  hyper_spin hyper = SwitchedOn();
  ASSERT_EQ(HYPER_SPIN_GLOW_MAX * HYPER_SPIN_SPEED_STEP / HYPER_SPIN_EXTRA_SPEED_MAX,
    HyperSpinGlow(&hyper, HYPER_SPIN_FASTEST_SPIN));
}

UTEST(hyperspin, he_glows_half_as_much_with_the_boost_half_built) {
  hyper_spin hyper = SwitchedOn();
  KeepTapping(&hyper, FRAMES_TO_TOP_SPEED / 2 - FRAMES_OF_SPEED_FROM_SWITCHING_ON);
  ASSERT_EQ(HYPER_SPIN_GLOW_MAX / 2, HyperSpinGlow(&hyper, HYPER_SPIN_FASTEST_SPIN));
}

UTEST(hyperspin, his_glow_fades_as_the_boost_runs_out) {
  hyper_spin hyper = AtTopSpeed();
  Wait(&hyper, HYPER_SPIN_TAP_GAP + 1);
  ASSERT_EQ(HYPER_SPIN_GLOW_MAX * (HYPER_SPIN_EXTRA_SPEED_MAX - HYPER_SPIN_SPEED_DROP) / HYPER_SPIN_EXTRA_SPEED_MAX,
    HyperSpinGlow(&hyper, HYPER_SPIN_FASTEST_SPIN));
}

/* one channel of one light, the only colour set, after turning the lights red by glow */
static int16_t TurnedRed(int light, int channel, int16_t value, int32_t glow) {
  matn16 color_mat = {};

  color_mat.m[light][channel] = value;
  HyperSpinTurnRed(&color_mat, glow);
  return color_mat.m[light][channel];
}

#define RED   0
#define GREEN 1
#define BLUE  2

UTEST(hyperspin, a_red_goes_up_by_the_glow) {
  ASSERT_EQ(1000 * (100 + HYPER_SPIN_GLOW_MAX) / 100, TurnedRed(0, RED, 1000, HYPER_SPIN_GLOW_MAX));
}

UTEST(hyperspin, a_green_goes_down_by_the_glow) {
  ASSERT_EQ(1000 * (100 - HYPER_SPIN_GLOW_MAX) / 100, TurnedRed(0, GREEN, 1000, HYPER_SPIN_GLOW_MAX));
}

UTEST(hyperspin, a_blue_goes_down_by_the_glow) {
  ASSERT_EQ(1000 * (100 - HYPER_SPIN_GLOW_MAX) / 100, TurnedRed(0, BLUE, 1000, HYPER_SPIN_GLOW_MAX));
}

UTEST(hyperspin, the_second_light_turns_red_too) {
  ASSERT_EQ(1000 * (100 + HYPER_SPIN_GLOW_MAX) / 100, TurnedRed(1, RED, 1000, HYPER_SPIN_GLOW_MAX));
}

UTEST(hyperspin, the_third_light_turns_red_too) {
  ASSERT_EQ(1000 * (100 + HYPER_SPIN_GLOW_MAX) / 100, TurnedRed(2, RED, 1000, HYPER_SPIN_GLOW_MAX));
}

UTEST(hyperspin, no_glow_leaves_a_light_as_it_is) {
  ASSERT_EQ(1000, TurnedRed(0, RED, 1000, 0));
}

UTEST(hyperspin, a_green_below_zero_goes_down_toward_zero) {
  ASSERT_EQ(-1000 * (100 - HYPER_SPIN_GLOW_MAX) / 100, TurnedRed(0, GREEN, -1000, HYPER_SPIN_GLOW_MAX));
}

UTEST(hyperspin, the_brightest_red_is_capped_rather_than_wrapping) {
  ASSERT_EQ(INT16_MAX, TurnedRed(0, RED, INT16_MAX, HYPER_SPIN_GLOW_MAX));
}

UTEST(hyperspin, the_lowest_red_is_capped_rather_than_wrapping) {
  ASSERT_EQ(INT16_MIN, TurnedRed(0, RED, INT16_MIN, HYPER_SPIN_GLOW_MAX));
}

static int IsBlack(rgb8 color) {
  return color.r == 0 && color.g == 0 && color.b == 0;
}

UTEST(hyperspin, his_halo_is_black_with_no_glow) {
  ASSERT_TRUE(IsBlack(HyperSpinHaloColor(0)));
}

UTEST(hyperspin, his_halos_red_is_full_at_full_glow) {
  ASSERT_EQ(HYPER_SPIN_HALO_COLOR.r, HyperSpinHaloColor(HYPER_SPIN_GLOW_MAX).r);
}

UTEST(hyperspin, his_halos_green_is_full_at_full_glow) {
  ASSERT_EQ(HYPER_SPIN_HALO_COLOR.g, HyperSpinHaloColor(HYPER_SPIN_GLOW_MAX).g);
}

UTEST(hyperspin, his_halos_blue_is_full_at_full_glow) {
  ASSERT_EQ(HYPER_SPIN_HALO_COLOR.b, HyperSpinHaloColor(HYPER_SPIN_GLOW_MAX).b);
}

UTEST(hyperspin, his_halos_red_is_half_at_half_glow) {
  ASSERT_EQ(HYPER_SPIN_HALO_COLOR.r / 2, HyperSpinHaloColor(HYPER_SPIN_GLOW_MAX / 2).r);
}

UTEST(hyperspin, his_halos_green_is_half_at_half_glow) {
  ASSERT_EQ(HYPER_SPIN_HALO_COLOR.g / 2, HyperSpinHaloColor(HYPER_SPIN_GLOW_MAX / 2).g);
}

UTEST(hyperspin, his_halo_is_no_brighter_than_full_past_full_glow) {
  ASSERT_EQ(HYPER_SPIN_HALO_COLOR.r, HyperSpinHaloColor(HYPER_SPIN_GLOW_MAX * 2).r);
}

UTEST(hyperspin, his_halo_is_black_below_zero_glow) {
  ASSERT_TRUE(IsBlack(HyperSpinHaloColor(-HYPER_SPIN_GLOW_MAX)));
}

UTEST(hyperspin, his_wobble_starts_straight) {
  ASSERT_EQ(0, HyperSpinWobble(0));
}

UTEST(hyperspin, his_wobble_swings_all_the_way_one_side_a_quarter_way_through) {
  ASSERT_EQ(HYPER_SPIN_WOBBLE_MAX, HyperSpinWobble(HYPER_SPIN_WOBBLE_FRAMES / 4));
}

UTEST(hyperspin, his_wobble_swings_all_the_way_the_other_side_three_quarters_way_through) {
  ASSERT_EQ(-HYPER_SPIN_WOBBLE_MAX, HyperSpinWobble(HYPER_SPIN_WOBBLE_FRAMES * 3 / 4));
}

UTEST(hyperspin, his_wobble_is_straight_again_after_a_whole_swing) {
  ASSERT_EQ(0, HyperSpinWobble(HYPER_SPIN_WOBBLE_FRAMES));
}

UTEST(hyperspin, his_wobble_keeps_swinging_at_the_biggest_frame_count) {
  ASSERT_EQ(HYPER_SPIN_WOBBLE_MAX, HyperSpinWobble(0xFFFFFFF0u + HYPER_SPIN_WOBBLE_FRAMES / 4));
}

UTEST(hyperspin, an_air_spin_ending_on_the_floor_goes_back_in_as_a_ground_spin) {
  ASSERT_EQ(CRASH_GROUND_SPIN_STATE, HyperSpinSpinToResume(CRASH_AIR_SPIN_STATE, 1));
}

UTEST(hyperspin, an_air_spin_ending_in_the_air_goes_back_in_as_an_air_spin) {
  ASSERT_EQ(CRASH_AIR_SPIN_STATE, HyperSpinSpinToResume(CRASH_AIR_SPIN_STATE, 0));
}

UTEST(hyperspin, a_ground_spin_ending_on_the_floor_goes_back_in_as_a_ground_spin) {
  ASSERT_EQ(CRASH_GROUND_SPIN_STATE, HyperSpinSpinToResume(CRASH_GROUND_SPIN_STATE, 1));
}

UTEST(hyperspin, a_ground_spin_ending_off_the_floor_goes_back_in_as_a_ground_spin) {
  ASSERT_EQ(CRASH_GROUND_SPIN_STATE, HyperSpinSpinToResume(CRASH_GROUND_SPIN_STATE, 0));
}

/* the game's screen_shake is in pixels, times 256 */
#define SHAKE_PIXELS(pixels) ((pixels) * 256)

UTEST(hyperspin, the_screen_does_not_shake_without_the_boost) {
  hyper_spin hyper = {};
  ASSERT_EQ(0, HyperSpinShakeScreen(0, &hyper, 0));
}

UTEST(hyperspin, the_screen_shakes_fully_at_top_speed) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(SHAKE_PIXELS(HYPER_SPIN_SHAKE_MAX), HyperSpinShakeScreen(0, &hyper, 0));
}

UTEST(hyperspin, the_screen_shakes_the_other_way_on_the_next_frame) {
  hyper_spin hyper = AtTopSpeed();
  ASSERT_EQ(SHAKE_PIXELS(-HYPER_SPIN_SHAKE_MAX), HyperSpinShakeScreen(0, &hyper, 1));
}

UTEST(hyperspin, the_screen_does_not_shake_with_the_boost_barely_built) {
  hyper_spin hyper = {};
  hyper.extra_speed = HYPER_SPIN_SPEED_STEP;
  ASSERT_EQ(0, HyperSpinShakeScreen(0, &hyper, 0));
}

UTEST(hyperspin, the_screen_shakes_a_pixel_with_the_boost_half_built) {
  hyper_spin hyper = {};
  hyper.extra_speed = HYPER_SPIN_EXTRA_SPEED_MAX / 2;
  ASSERT_EQ(SHAKE_PIXELS(1), HyperSpinShakeScreen(0, &hyper, 0));
}

UTEST(hyperspin, a_bigger_shake_of_the_games_is_kept) {
  hyper_spin hyper = AtTopSpeed();
  int32_t games = SHAKE_PIXELS(-(HYPER_SPIN_SHAKE_MAX + 1));
  ASSERT_EQ(games, HyperSpinShakeScreen(games, &hyper, 0));
}

UTEST(hyperspin, a_shake_of_the_games_as_big_as_hyper_spins_is_kept) {
  hyper_spin hyper = AtTopSpeed();
  int32_t games = SHAKE_PIXELS(-HYPER_SPIN_SHAKE_MAX);
  ASSERT_EQ(games, HyperSpinShakeScreen(games, &hyper, 0));
}

UTEST(hyperspin, a_smaller_shake_of_the_games_gives_way_to_hyper_spins) {
  hyper_spin hyper = AtTopSpeed();
  int32_t games = -SHAKE_PIXELS(HYPER_SPIN_SHAKE_MAX) / 2;
  ASSERT_EQ(SHAKE_PIXELS(HYPER_SPIN_SHAKE_MAX), HyperSpinShakeScreen(games, &hyper, 0));
}

#define A_FRAME HYPER_SPIN_FRAME_TICKS

/* moving this far across the ground keeps his momentum: well past HYPER_SPIN_MOMENTUM_MIN */
#define RUNNING (HYPER_SPIN_MOMENTUM_MIN * 2)

static hyper_spin MovedAtTopSpeed(int32_t then_x, int32_t then_z) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, RUNNING, 0, A_FRAME);
  HyperSpinSeeMove(&hyper, then_x, then_z, A_FRAME);
  return hyper;
}

UTEST(hyperspin, losing_momentum_switches_it_off) {
  hyper_spin hyper = MovedAtTopSpeed(0, 0);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, losing_momentum_drops_his_boost) {
  hyper_spin hyper = MovedAtTopSpeed(0, 0);
  ASSERT_EQ(0, hyper.extra_speed);
}

UTEST(hyperspin, slowing_to_under_half_as_far_loses_momentum) {
  hyper_spin hyper = MovedAtTopSpeed(RUNNING / 2 - 1, 0);
  ASSERT_EQ(0, hyper.extra_speed);
}

UTEST(hyperspin, slowing_to_half_as_far_keeps_his_boost) {
  hyper_spin hyper = MovedAtTopSpeed(RUNNING / 2, 0);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}

UTEST(hyperspin, his_momentum_is_measured_across_the_ground_not_along_each_axis) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, RUNNING, RUNNING, A_FRAME);
  HyperSpinSeeMove(&hyper, RUNNING, 0, A_FRAME);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}

UTEST(hyperspin, stopping_from_the_least_momentum_loses_it) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, HYPER_SPIN_MOMENTUM_MIN, 0, A_FRAME);
  HyperSpinSeeMove(&hyper, 0, 0, A_FRAME);
  ASSERT_EQ(0, hyper.extra_speed);
}

UTEST(hyperspin, stopping_from_under_the_least_momentum_keeps_his_boost) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, HYPER_SPIN_MOMENTUM_MIN - 1, 0, A_FRAME);
  HyperSpinSeeMove(&hyper, 0, 0, A_FRAME);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}

UTEST(hyperspin, standing_still_from_the_start_keeps_his_boost) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, 0, 0, A_FRAME);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}

UTEST(hyperspin, the_biggest_moves_keep_his_boost) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, INT32_MIN, INT32_MIN, A_FRAME);
  HyperSpinSeeMove(&hyper, INT32_MIN, INT32_MIN, A_FRAME);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}

UTEST(hyperspin, he_has_momentum_moving_the_least_that_counts) {
  hyper_spin hyper = {};
  HyperSpinSeeMove(&hyper, HYPER_SPIN_MOVING_MIN, 0, A_FRAME);
  ASSERT_EQ(1, HyperSpinHasMomentum(&hyper));
}

UTEST(hyperspin, he_has_no_momentum_moving_under_the_least_that_counts) {
  hyper_spin hyper = {};
  HyperSpinSeeMove(&hyper, HYPER_SPIN_MOVING_MIN - 1, 0, A_FRAME);
  ASSERT_EQ(0, HyperSpinHasMomentum(&hyper));
}

UTEST(hyperspin, he_has_no_momentum_before_he_has_moved) {
  hyper_spin hyper = {};
  ASSERT_EQ(0, HyperSpinHasMomentum(&hyper));
}

UTEST(hyperspin, moving_further_over_a_longer_frame_keeps_his_boost) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, RUNNING * 3, 0, A_FRAME * 3);
  HyperSpinSeeMove(&hyper, RUNNING, 0, A_FRAME);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}

UTEST(hyperspin, moving_less_far_over_a_shorter_frame_keeps_his_boost) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, RUNNING, 0, A_FRAME);
  HyperSpinSeeMove(&hyper, RUNNING / 2 - 1, 0, A_FRAME / 2);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}

UTEST(hyperspin, a_move_over_no_ticks_is_measured_as_a_whole_frames) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, RUNNING, 0, A_FRAME);
  HyperSpinSeeMove(&hyper, RUNNING / 2 - 1, 0, 0);
  ASSERT_EQ(0, hyper.extra_speed);
}

UTEST(hyperspin, the_biggest_move_over_the_shortest_frame_keeps_his_boost) {
  hyper_spin hyper = AtTopSpeed();
  HyperSpinSeeMove(&hyper, INT32_MIN, INT32_MIN, 1);
  HyperSpinSeeMove(&hyper, INT32_MIN, INT32_MIN, 1);
  ASSERT_EQ(HYPER_SPIN_EXTRA_SPEED_MAX, hyper.extra_speed);
}
