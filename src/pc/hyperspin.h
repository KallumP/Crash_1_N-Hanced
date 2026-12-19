#ifndef _PC_HYPERSPIN_H_
#define _PC_HYPERSPIN_H_

#include "common.h"
#include "geom.h"
#include "spin.h"

/*
 * hyper spin (pc): tapping spin over and over keeps crash spinning non-stop,
 * speeds him up and tilts him forward, until he stops tapping
 */
#define HYPER_SPIN_TAP_GAP 12 /* most frames between taps that keep it going */
#define HYPER_SPIN_TAPS    3  /* taps in a row that switch it on */

/* his speed is multiplied by HyperSpinSpeedScale / HYPER_SPIN_SPEED_NORMAL */
#define HYPER_SPIN_SPEED_NORMAL 256
#define HYPER_SPIN_SPEED_MAX    512 /* twice as fast */
#define HYPER_SPIN_SPEED_STEP   4   /* it builds by this each frame it's on: top speed in about 2 seconds */
#define HYPER_SPIN_SPEED_DROP   32  /* and falls by this each frame it's off */

/* how far forward he tilts at top speed: 0x1000 is a whole turn */
#define HYPER_SPIN_TILT_MAX 0x100

/* the way he leans swings this far either side of the way he travels, and back, every HYPER_SPIN_WOBBLE_FRAMES */
#define HYPER_SPIN_WOBBLE_MAX    0x100
#define HYPER_SPIN_WOBBLE_FRAMES 16

/* how far, in percent, the light on him turns red at top speed: red up by it, green and blue down */
#define HYPER_SPIN_GLOW_MAX 80

/* the halo round him at full glow: a soft disc added over what's behind him */
static const rgb8 HYPER_SPIN_HALO_COLOR = { 255, 40, 20 };

#define HYPER_SPIN_TOP_SPEED (((int64_t)CRASH_SPIN_SPEED * HYPER_SPIN_SPEED_MAX) / HYPER_SPIN_SPEED_NORMAL)

typedef struct {
  int frames_since_tap;
  int taps_in_a_row; /* each within HYPER_SPIN_TAP_GAP of the last */
  int32_t extra_speed;
  uint32_t last_state;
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

#endif /* _PC_HYPERSPIN_H_ */
