#ifndef _PC_GFX_SHADOW_ORDER_H_
#define _PC_GFX_SHADOW_ORDER_H_

#include "pcgfx.h"

/*
 * tris are in the order they're drawn, by their corners' average depth, so a big floor triangle reaching under a
 * shadow (GL_PRIM_SHADOW_ON_FLOOR) can come after it and be drawn over it: each such shadow is moved to just after
 * the last of them
 */
extern void ShadowsAfterTheirFloor(poly3i *tris, int count);

#endif /* _PC_GFX_SHADOW_ORDER_H_ */
