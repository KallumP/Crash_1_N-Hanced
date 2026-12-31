#ifndef _PC_BONUS_RETURN_H_
#define _PC_BONUS_RETURN_H_

#include "common.h"
#include "gool.h"

/*
 * where crash comes back after a bonus round (pc): the token counter saves the level when
 * the third token is counted, and a save takes the saver's own position, which for the
 * counter is a place on the screen. the game swapped in the token's only once a checkpoint
 * had been broken, so on The Lab, whose tokens all come first, crash came back off the
 * level and died until his lives ran out
 */
#define TOKEN_COUNTER_EXEC_EID 0x4e938ccd /* DispC: the hud counters' exec */

extern vec BonusReturnSpot(gool_object *saver, vec saved_spot, vec token_spot);

#endif /* _PC_BONUS_RETURN_H_ */
