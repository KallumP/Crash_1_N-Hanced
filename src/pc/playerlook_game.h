#ifndef _PC_PLAYERLOOK_GAME_H_
#define _PC_PLAYERLOOK_GAME_H_

#include "gool.h"

/* a player's rot and colors are game state: they're kept before his draw changes them, and put back after it */
extern void PlayerLookKeep(gool_object *obj);
extern void PlayerLookPutBack(gool_object *obj);
/* leans him forward the way he's going, whichever way his spin has turned him */
extern void PlayerLookLean(gool_object *obj, int32_t way, int32_t tilt);

#endif /* _PC_PLAYERLOOK_GAME_H_ */
