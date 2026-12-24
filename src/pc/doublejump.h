#ifndef _PC_DOUBLEJUMP_H_
#define _PC_DOUBLEJUMP_H_

#include "geom.h"
#include "jumpgrace.h"

/*
 * double jump: crash can jump once more while in the air. a jump tapped
 * off the floor counts him as on it for that frame, so his gool code jumps
 * again, once until he lands. a tap in the frames before he lands on a box
 * that bounces him is left to the box: he bounces off it as he would without
 * the double jump
 */
typedef struct {
  jump_grace late_jump; /* walking off a ledge, his gool code jumps for a few frames itself */
  int air_jump_used; /* he has jumped in the air since he was last on the floor */
  int air_jump_tried; /* it was taken last frame */
} double_jump;

#define DOUBLE_JUMP_LANDING_FRAMES    5          /* frames before he lands that a tap is left to the box */
#define DOUBLE_JUMP_FRAME_TICKS       34         /* a frame at 30 a second */
#define DOUBLE_JUMP_GRAVITY           4000       /* off his velocity a tick, as the game takes it */
#define DOUBLE_JUMP_FASTEST_FALL      (-0x2EE000) /* the game lets him fall no faster */
#define DOUBLE_JUMP_LANDING_STEP_UP   62500      /* the game lands him on a top this far above his feet */

extern int32_t DoubleJumpLandingReach(int32_t velocity_y);
extern int DoubleJumpBoxBouncesHim(int gool_type, int subtype);
extern int DoubleJumpBoxIsUnderFeet(const bound *footprint, const bound *box, int32_t reach);
extern int DoubleJumpTakeAirJump(double_jump *jump, int on_floor, int32_t velocity_y, int jump_tapped);

#endif /* _PC_DOUBLEJUMP_H_ */
