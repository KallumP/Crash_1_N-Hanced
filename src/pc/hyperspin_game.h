#ifndef _PC_HYPERSPIN_GAME_H_
#define _PC_HYPERSPIN_GAME_H_

#include "gool.h"

extern void HyperSpinPlayerUpdate(gool_object *player);
/* scales a player's speed by his boost, and notes it for his glow */
extern int32_t HyperSpinPlayerSpeed(gool_object *obj, int32_t speed);
/* leans and reddens a player to be drawn, between PlayerLookKeep and PlayerLookPutBack */
extern void HyperSpinChangeLook(gool_object *obj);
/* once his look is put back */
extern void HyperSpinDrawHalo(gool_object *obj, void *ot);

#endif /* _PC_HYPERSPIN_GAME_H_ */
