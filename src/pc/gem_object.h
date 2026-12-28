#ifndef _PC_GEM_OBJECT_H_
#define _PC_GEM_OBJECT_H_

#include "formats/gool.h"

#define GEM_OBJECT_TYPE 58 /* the game's GemsC: the gems, and the platforms they make */

static inline int ExecIsGems(const gool_header *exec) { return exec->type == GEM_OBJECT_TYPE; }

#endif /* _PC_GEM_OBJECT_H_ */
