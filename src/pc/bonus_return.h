#ifndef _PC_BONUS_RETURN_H_
#define _PC_BONUS_RETURN_H_

#include "common.h"
#include "gool.h"

/* the token counter saves the level for a bonus round, and a save takes the saver's own position:
   a place on the screen for the counter, unless a checkpoint was broken first (The Lab has none) */
#define TOKEN_COUNTER_EXEC_EID 0x4e938ccd /* DispC: the hud counters' exec */

extern vec BonusReturnSpot(gool_object *saver, vec saved_spot, vec token_spot);

#endif /* _PC_BONUS_RETURN_H_ */
