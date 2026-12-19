#include "utest.h"
#include "pc/hyperspin.h"

static void Wait(hyper_spin *hyper, int frames) {
  int i;

  for (i = 0; i < frames; i++)
    HyperSpinUpdate(hyper, 0);
}

/* taps taps, each gap frames after the last */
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
  hyper_spin hyper = TappedEvery(2, HYPER_SPIN_TAPS);
  Wait(&hyper, HYPER_SPIN_TAP_GAP);
  ASSERT_TRUE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, a_frame_past_the_longest_gap_without_a_tap_switches_it_off) {
  hyper_spin hyper = TappedEvery(2, HYPER_SPIN_TAPS);
  Wait(&hyper, HYPER_SPIN_TAP_GAP + 1);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

UTEST(hyperspin, a_tap_after_it_switches_off_does_not_switch_it_on) {
  hyper_spin hyper = TappedEvery(2, HYPER_SPIN_TAPS);
  Wait(&hyper, HYPER_SPIN_TAP_GAP + 1);
  HyperSpinUpdate(&hyper, 1);
  ASSERT_FALSE(HyperSpinIsOn(&hyper));
}

