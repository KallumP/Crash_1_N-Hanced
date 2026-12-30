#ifndef _UVMAP_H_
#define _UVMAP_H_

#include "common.h"
#include "geom.h"

/* a region of a texture page: 4, 8, 16, 32 or 64 texels a side, its corners in one of 24 orders */
#define REGION_SIZES  5
#define REGION_ORDERS 24

extern const quad28_t uv_map[REGION_ORDERS * REGION_SIZES * REGION_SIZES];

#endif /* _UVMAP_H_ */
