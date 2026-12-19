#ifndef _PC_HYPERSPIN_GAME_H_
#define _PC_HYPERSPIN_GAME_H_

#include "gool.h"

extern void HyperSpinPlayerUpdate(gool_object *player);
/* scales a player's speed by his boost, and notes it for his glow */
extern int32_t HyperSpinPlayerSpeed(gool_object *obj, int32_t speed);
/* his rot and colors are game state: they're changed only for his draw, and put back after it, before his halo */
extern void HyperSpinBeforeDraw(gool_object *obj);
extern void HyperSpinAfterDraw(gool_object *obj, void *ot);

#endif /* _PC_HYPERSPIN_GAME_H_ */
