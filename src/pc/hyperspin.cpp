#include "hyperspin.h"
#include "math.h"
#include "gfx/halo.h"

/* stops one past the gap, which is all it needs to tell */
static void CountFrameSinceTap(hyper_spin *hyper) {
  if (hyper->frames_since_tap <= HYPER_SPIN_TAP_GAP)
    hyper->frames_since_tap++;
}

static void ForgetTapsAfterGap(hyper_spin *hyper) {
  if (hyper->frames_since_tap > HYPER_SPIN_TAP_GAP)
    hyper->taps_in_a_row = 0;
}

static void CountTap(hyper_spin *hyper) {
  if (hyper->taps_in_a_row < HYPER_SPIN_TAPS)
    hyper->taps_in_a_row++;
  hyper->frames_since_tap = 0;
}

static void RampSpeed(hyper_spin *hyper) {
  if (HyperSpinIsOn(hyper))
    hyper->extra_speed = min(hyper->extra_speed + HYPER_SPIN_SPEED_STEP, HYPER_SPIN_EXTRA_SPEED_MAX);
  else
    hyper->extra_speed = max(hyper->extra_speed - HYPER_SPIN_SPEED_DROP, 0);
}

void HyperSpinUpdate(hyper_spin *hyper, int spin_tapped) {
  CountFrameSinceTap(hyper);
  ForgetTapsAfterGap(hyper);
  if (spin_tapped)
    CountTap(hyper);
  RampSpeed(hyper);
}

int HyperSpinIsOn(const hyper_spin *hyper) {
  return hyper->taps_in_a_row >= HYPER_SPIN_TAPS;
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

static int32_t ByExtraSpeed(const hyper_spin *hyper, int32_t most) {
  return (hyper->extra_speed * most) / HYPER_SPIN_EXTRA_SPEED_MAX;
}

int32_t HyperSpinTilt(const hyper_spin *hyper) {
  return ByExtraSpeed(hyper, HYPER_SPIN_TILT_MAX);
}

/* by his speed, faded in and out with the boost so it never jumps */
int32_t HyperSpinGlow(const hyper_spin *hyper, int32_t speed) {
  int64_t fastest = HYPER_SPIN_FASTEST_SPIN;
  int32_t by_speed;

  if (speed <= 0) { return 0; }
  by_speed = (int32_t)((min((int64_t)speed, fastest) * HYPER_SPIN_GLOW_MAX) / fastest);
  return ByExtraSpeed(hyper, by_speed);
}

static int16_t ScaledToPercent(int16_t value, int32_t percent) {
  int32_t scaled = (value * percent) / 100;

  if (scaled > INT16_MAX) { return INT16_MAX; }
  if (scaled < INT16_MIN) { return INT16_MIN; }
  return (int16_t)scaled;
}

/* color_mat's rows are his three lights, its columns their red, green and blue */
void HyperSpinTurnRed(matn16 *color_mat, int32_t glow) {
  int light;

  for (light = 0; light < 3; light++) {
    color_mat->m[light][0] = ScaledToPercent(color_mat->m[light][0], 100 + glow);
    color_mat->m[light][1] = ScaledToPercent(color_mat->m[light][1], 100 - glow);
    color_mat->m[light][2] = ScaledToPercent(color_mat->m[light][2], 100 - glow);
  }
}

rgb8 HyperSpinHaloColor(int32_t glow) {
  int32_t capped = max(min(glow, HYPER_SPIN_GLOW_MAX), 0);

  return HaloScaledColor(HYPER_SPIN_HALO_COLOR, capped * 100 / HYPER_SPIN_GLOW_MAX);
}

int32_t HyperSpinWobble(uint32_t frame) {
  uint32_t turn;

  turn = (frame % HYPER_SPIN_WOBBLE_FRAMES) * 0x1000 / HYPER_SPIN_WOBBLE_FRAMES;
  return (HYPER_SPIN_WOBBLE_MAX * msin(turn)) / 0x1000;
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

/* the air spin, entered on the floor, launches a jump */
uint32_t HyperSpinSpinToResume(uint32_t ended_spin, int on_floor) {
  if (ended_spin == CRASH_AIR_SPIN_STATE && on_floor) { return CRASH_GROUND_SPIN_STATE; }
  return ended_spin;
}

/* rounded, not cut down: the screen only shakes in whole pixels, and there are few of them */
static int32_t ShakePixels(const hyper_spin *hyper) {
  int32_t half = HYPER_SPIN_EXTRA_SPEED_MAX / 2;

  return (hyper->extra_speed * HYPER_SPIN_SHAKE_MAX + half) / HYPER_SPIN_EXTRA_SPEED_MAX;
}

/* shake is the game's screen_shake: pixels times 256, which the game flips and shrinks a pixel each frame */
int32_t HyperSpinShakeScreen(int32_t shake, const hyper_spin *hyper, uint32_t frame) {
  int32_t ours;

  ours = ShakePixels(hyper) << 8;
  if (abs(shake) >= ours) { return shake; }
  if (frame % 2) { return -ours; }
  return ours;
}

/* far enough past any real move in a frame, and small enough that its square, made per frame and twice over, fits */
#define MOVE_CAP (1 << 24)

static int64_t Capped(int32_t moved) {
  if (moved > MOVE_CAP) { return MOVE_CAP; }
  if (moved < -MOVE_CAP) { return -MOVE_CAP; }
  return moved;
}

/* the game moves him by how long the frame took: a stutter's long frame moves him further */
static int64_t PerFrame(int32_t moved, int32_t ticks) {
  if (ticks <= 0) { ticks = HYPER_SPIN_FRAME_TICKS; }
  return Capped(moved) * HYPER_SPIN_FRAME_TICKS / ticks;
}

/* squared, so it needs no square root: a move under half as far has under a quarter of the square */
static int64_t MoveSquared(int32_t moved_x, int32_t moved_z, int32_t ticks) {
  int64_t x = PerFrame(moved_x, ticks);
  int64_t z = PerFrame(moved_z, ticks);

  return x * x + z * z;
}

static int LostMomentum(int64_t last_squared, int64_t now_squared) {
  int64_t least = HYPER_SPIN_MOMENTUM_MIN;

  return last_squared >= least * least && now_squared * 4 < last_squared;
}

void HyperSpinSeeMove(hyper_spin *hyper, int32_t moved_x, int32_t moved_z, int32_t ticks) {
  int64_t now_squared = MoveSquared(moved_x, moved_z, ticks);

  if (LostMomentum(hyper->last_move_squared, now_squared))
    *hyper = {};
  hyper->last_move_squared = now_squared;
}

int HyperSpinHasMomentum(const hyper_spin *hyper) {
  int64_t least = HYPER_SPIN_MOVING_MIN;

  return hyper->last_move_squared >= least * least;
}
