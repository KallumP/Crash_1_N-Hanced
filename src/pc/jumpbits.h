#ifndef _PC_JUMPBITS_H_
#define _PC_JUMPBITS_H_

/* crash's own bits for jumping: his gool code jumps when jump is tapped while he's on the floor */
#define CRASH_ON_FLOOR    0x1     /* his status_a bit while he's on the floor */
#define CRASH_FLOOR_BITS  0x40001 /* his status_a bits for being on the floor */
#define CRASH_JUMP_BUTTON 0x40    /* the jump button (X) */

#endif /* _PC_JUMPBITS_H_ */
