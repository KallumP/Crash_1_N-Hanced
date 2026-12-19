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

int32_t HyperSpinScaleSpeed(const hyper_spin *hyper, int32_t speed) {
  int64_t scaled = ((int64_t)speed * HyperSpinSpeedScale(hyper)) / HYPER_SPIN_SPEED_NORMAL;
  if (scaled > INT32_MAX) { return INT32_MAX; }
  if (scaled < INT32_MIN) { return INT32_MIN; }
  return (int32_t)scaled;
}

static int EndOfSpin(uint32_t last_state, uint32_t state) {
  return (last_state == CRASH_GROUND_SPIN_STATE && state == CRASH_GROUND_SPIN_END_STATE)
    || (last_state == CRASH_AIR_SPIN_STATE && state == CRASH_FALL_STATE);
}

void HyperSpinSeeState(hyper_spin *hyper, uint32_t state) {
  hyper->last_state = state;
}

int HyperSpinSpinEnded(const hyper_spin *hyper, uint32_t state) {
  return HyperSpinIsOn(hyper) && EndOfSpin(hyper->last_state, state);
}
