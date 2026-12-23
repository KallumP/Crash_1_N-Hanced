#ifndef _PC_GOOL_POSITION_H_
#define _PC_GOOL_POSITION_H_

#include "gool.h"

/* a script can measure from an object that isn't there: the ps1 reads whatever is in low memory, a pc crashes */
extern vec GoolObjectPosition(const gool_object *obj);
extern vec GoolOperandPosition(const uint32_t *operand);

#define GOOL_PLAYER_LINK_POSITION 0xD48 /* the operand for link 5 (player), register 8 (trans) */
extern vec GoolPlayerLinkPosition(gool_object *obj);

#endif /* _PC_GOOL_POSITION_H_ */
