#ifndef _PC_DARK_MAP_LIGHT_H_
#define _PC_DARK_MAP_LIGHT_H_

#include "geom.h"

#ifdef __cplusplus
extern "C" {
#endif

/* how far a map corner fades to the dark, from 0 (its own colour) to 4096 (all dark), by how far
   its place in the level is from the light; ambient is the darkness everywhere, lower when lit */
extern int32_t DarkMapCornerShade(vec corner_in_level, vec light, int32_t ambient,
  uint32_t shamt_add, uint32_t shamt_sub);

#ifdef __cplusplus
}
#endif

#endif /* _PC_DARK_MAP_LIGHT_H_ */
