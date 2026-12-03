#ifndef _PC_GFX_WORLDCULL_H_
#define _PC_GFX_WORLDCULL_H_

#include "geom.h"

/*
 * whether a world polygon with these screen corners isn't drawn (pc)
 */
static inline int WorldPolygonCulled(vec *v, int custom_level) {
  return 0;
}

#endif /* _PC_GFX_WORLDCULL_H_ */
