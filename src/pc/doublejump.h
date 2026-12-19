#ifndef _PC_DOUBLEJUMP_H_
#define _PC_DOUBLEJUMP_H_

/*
 * double jump (pc): crash can jump once more while in the air. a jump tapped
 * off the floor counts him as on it for that frame, so his gool code jumps
 * again, once until he lands
 */
typedef struct {
  int air_jump_used; /* he has jumped in the air since he was last on the floor */
} double_jump;

extern int DoubleJumpCountsAsFloor(double_jump *jump, int on_floor, int jump_tapped);

#endif /* _PC_DOUBLEJUMP_H_ */
