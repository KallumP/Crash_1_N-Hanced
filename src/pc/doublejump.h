#ifndef _PC_DOUBLEJUMP_H_
#define _PC_DOUBLEJUMP_H_

#include "geom.h"
#include "jumpgrace.h"

/*
 * double jump (pc): crash can jump once more while in the air. a jump tapped
 * off the floor counts him as on it for that frame, so his gool code jumps
 * again, once until he lands
 */
typedef struct {
  jump_grace late_jump; /* walking off a ledge, his gool code jumps for a few frames itself */
  int air_jump_used; /* he has jumped in the air since he was last on the floor */
  int air_jump_tried; /* it was taken last frame */
} double_jump;

/*
 * a jump tapped just above a box is left to the box: he lands and bounces off it, as he would
 * without the double jump. just above is as far as he falls in the next few frames
 */
#define DOUBLE_JUMP_LANDING_FRAMES 4
#define DOUBLE_JUMP_LEAST_REACH    0x6400 /* a slow fall still reaches this far: a quarter of a box */

extern int32_t DoubleJumpLandingReach(int32_t velocity_y, int32_t frame_ticks);
extern int DoubleJumpBoxIsUnderFeet(const bound *player, const bound *box, int32_t reach);
extern int DoubleJumpTakeAirJump(double_jump *jump, int on_floor, int32_t velocity_y, int jump_tapped,
  int landing_soon);

#endif /* _PC_DOUBLEJUMP_H_ */
