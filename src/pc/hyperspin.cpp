#include "hyperspin.h"

static void CountFrame(hyper_spin *hyper) {
  if (hyper->frames_since_tap <= HYPER_SPIN_TAP_GAP)
    hyper->frames_since_tap++;
  if (hyper->frames_since_tap > HYPER_SPIN_TAP_GAP)
    hyper->taps = 0;
}

static void CountTap(hyper_spin *hyper) {
  if (hyper->taps < HYPER_SPIN_TAPS)
    hyper->taps++;
  hyper->frames_since_tap = 0;
}

static void ChangeSpeed(hyper_spin *hyper) {
  int32_t top;

  top = HYPER_SPIN_SPEED_MAX - HYPER_SPIN_SPEED_NORMAL;
  if (HyperSpinIsOn(hyper))
    hyper->extra_speed = min(hyper->extra_speed + HYPER_SPIN_SPEED_STEP, top);
  else
    hyper->extra_speed = max(hyper->extra_speed - HYPER_SPIN_SPEED_DROP, 0);
}

void HyperSpinUpdate(hyper_spin *hyper, int spin_tapped) {
  CountFrame(hyper);
  if (spin_tapped)
    CountTap(hyper);
  ChangeSpeed(hyper);
}

int HyperSpinIsOn(const hyper_spin *hyper) {
  return hyper->taps >= HYPER_SPIN_TAPS;
}

int32_t HyperSpinSpeedScale(const hyper_spin *hyper) {
  return HYPER_SPIN_SPEED_NORMAL + hyper->extra_speed;
}

int HyperSpinSpinToResume(hyper_spin *hyper, uint32_t state) {
  return HYPER_SPIN_NO_RESUME;
}
