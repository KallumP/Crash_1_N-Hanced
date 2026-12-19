#ifndef _PC_HYPERSPIN_GAME_H_
#define _PC_HYPERSPIN_GAME_H_

#include "gool.h"

extern void HyperSpinPlayerUpdate(gool_object *player);
extern int32_t HyperSpinPlayerSpeed(gool_object *obj, int32_t speed);
/* a player leans forward and glows red while drawn, and is put back after */
extern void HyperSpinBeforeDraw(gool_object *obj);
extern void HyperSpinAfterDraw(gool_object *obj);
extern void HyperSpinDrawHalo(gool_object *obj, void *ot);

#endif /* _PC_HYPERSPIN_GAME_H_ */
