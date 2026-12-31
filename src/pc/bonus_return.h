#ifndef _PC_BONUS_RETURN_H_
#define _PC_BONUS_RETURN_H_

#include "common.h"
#include "gool.h"

/* the hud saves the level only to start a bonus round, and a save takes the saver's own position:
   a place on the screen for the hud, unless a checkpoint was broken first (The Lab's comes later) */
extern vec BonusReturnSpot(gool_object *saver, vec saved_spot, vec token_spot);

#endif /* _PC_BONUS_RETURN_H_ */
