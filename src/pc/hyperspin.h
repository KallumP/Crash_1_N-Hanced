#ifndef _PC_HYPERSPIN_H_
#define _PC_HYPERSPIN_H_

#include "common.h"
#include "geom.h"
#include "spin.h"

/*
 * hyper spin: tapping spin over and over while running keeps crash spinning non-stop, speeds him up, leans him
 * forward, turns him red and shakes the screen, until he stops tapping or runs into something
 */
#define HYPER_SPIN_TAP_GAP 12 /* most frames between taps that keep it going */
#define HYPER_SPIN_TAPS    3  /* taps in a row that switch it on */

/* his speed is multiplied by HyperSpinSpeedScale / HYPER_SPIN_SPEED_NORMAL */
#define HYPER_SPIN_SPEED_NORMAL 256
#define HYPER_SPIN_SPEED_MAX    512 /* twice as fast */
#define HYPER_SPIN_SPEED_STEP   4   /* it builds by this each frame it's on: top speed in about 2 seconds */
#define HYPER_SPIN_SPEED_DROP   32  /* and falls by this each frame it's off */
#define HYPER_SPIN_EXTRA_SPEED_MAX (HYPER_SPIN_SPEED_MAX - HYPER_SPIN_SPEED_NORMAL)

/* how far forward he tilts at top speed: 0x1000 is a whole turn */
#define HYPER_SPIN_TILT_MAX 0x100

/* the way he leans swings this far either side of the way he travels, and back, every HYPER_SPIN_WOBBLE_FRAMES */
#define HYPER_SPIN_WOBBLE_MAX    0x100
#define HYPER_SPIN_WOBBLE_FRAMES 16

/* his glow, from 0 to this: the percent his lights turn red, and how bright his halo is */
#define HYPER_SPIN_GLOW_MAX 80

/* his ground spin at hyper spin's top speed, in his gool code's speed units: the speed of his fullest glow */
#define HYPER_SPIN_FASTEST_SPIN (((int64_t)CRASH_SPIN_SPEED * HYPER_SPIN_SPEED_MAX) / HYPER_SPIN_SPEED_NORMAL)

/* a whole frame, in the ticks the game moves him by: a move is measured as if made over this long */
#define HYPER_SPIN_FRAME_TICKS 34
/* losing momentum ends it: moving under half as far across the ground as last frame, from at least this far */
#define HYPER_SPIN_MOMENTUM_MIN 16384
/* and taps only count while he moves at least this far a frame: not pushed against a wall, or standing still */
#define HYPER_SPIN_MOVING_MIN 4096

/* how far the screen shakes up and down at top speed, in pixels */
#define HYPER_SPIN_SHAKE_MAX 1

static const rgb8 HYPER_SPIN_HALO_COLOR = { 255, 40, 20 }; /* at full glow */

typedef struct {
  int frames_since_tap;
  int taps_in_a_row; /* each within HYPER_SPIN_TAP_GAP of the last */
  int32_t extra_speed;
  uint32_t last_state;
  int64_t last_move_squared; /* how far he moved across the ground last frame, squared */
} hyper_spin;

extern void HyperSpinUpdate(hyper_spin *hyper, int spin_tapped);
extern int HyperSpinIsOn(const hyper_spin *hyper);
extern int32_t HyperSpinSpeedScale(const hyper_spin *hyper);
extern int32_t HyperSpinScaleSpeed(const hyper_spin *hyper, int32_t speed);
extern void HyperSpinSeeState(hyper_spin *hyper, uint32_t state);
extern int HyperSpinSpinEnded(const hyper_spin *hyper, uint32_t state);
extern uint32_t HyperSpinSpinToResume(uint32_t ended_spin, int on_floor);
extern int32_t HyperSpinTilt(const hyper_spin *hyper);
extern int32_t HyperSpinWobble(uint32_t frame);
extern int32_t HyperSpinGlow(const hyper_spin *hyper, int32_t speed);
extern void HyperSpinTurnRed(matn16 *color_mat, int32_t glow);
extern rgb8 HyperSpinHaloColor(int32_t glow);
extern int32_t HyperSpinShakeScreen(int32_t shake, const hyper_spin *hyper, uint32_t frame);
extern void HyperSpinSeeMove(hyper_spin *hyper, int32_t moved_x, int32_t moved_z, int32_t ticks);
extern int HyperSpinIsMoving(const hyper_spin *hyper);

#endif /* _PC_HYPERSPIN_H_ */
