#ifndef _PC_GOOL_POSITION_H_
#define _PC_GOOL_POSITION_H_

#include "gool.h"

/*
 * positions a script measures from, 0, 0, 0 when they're missing: a gunman spun in cortex power flies at
 * an object that isn't spawned. the ps1 can read a missing one's memory (address 0); a pc crashes
 */
extern vec GoolObjectPosition(const gool_object *obj);
extern vec GoolOperandPosition(const uint32_t *operand);

#define GOOL_PLAYER_LINK_POSITION 0xD48 /* the operand for link 5 (player), register 8 (trans) */
extern vec GoolPlayerLinkPosition(gool_object *obj);

#endif /* _PC_GOOL_POSITION_H_ */
