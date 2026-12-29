#ifndef _PC_SHADOW_DEPTH_H_
#define _PC_SHADOW_DEPTH_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * a shadow lies on a level's collision. a custom level's is in cells 128 high (MAP_CELL in the level editor's
 * builder/assembleLevel.ts), each floor's at the cell top nearest it, so the floor drawn can be half a cell over the
 * shadow, and would hide it
 */
#define SHADOW_FLOOR_OVER_IT 64

/* whether an object (of code's) is a shadow a floor can be over */
extern int ShadowIsSunk(const char *code, int in_custom_level);

/* where the line of sight to a shadow, z deep, meets a floor that far over it */
extern int32_t ShadowDepth(int32_t z, int32_t camera_height);

#ifdef __cplusplus
}
#endif

#endif /* _PC_SHADOW_DEPTH_H_ */
