#ifndef _PC_SEQUEL_CONVERT_H_
#define _PC_SEQUEL_CONVERT_H_

#include "common.h"
#include "geom.h"
#include "sequel_model.h"

/* a crash 2 or 3 model in crash 1's formats */
#define SEQUEL_TINT 127 /* a coloured vertex's own colour, as crash 1 tints it */

extern int SequelTexinfo(const sequel_model *model, const sequel_triangle *tri, texinfo *info);

#endif /* _PC_SEQUEL_CONVERT_H_ */
