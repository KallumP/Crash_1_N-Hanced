#ifndef _PC_GOOL_PAGING_H_
#define _PC_GOOL_PAGING_H_

#include "gool.h"

enum {
  GOOL_PAGING_OPEN = 1,
  GOOL_PAGING_CLOSE = 2,
  GOOL_PAGING_IS_LOADED = 3,
  GOOL_PAGING_FREE_PAGES = 4,
  GOOL_PAGING_PAGES_TO_LOAD = 5,
  GOOL_PAGING_OPEN_PHYSICAL = 6
};

extern void GoolPagingOp(gool_object *obj, int sop, uint32_t *arg);

#endif /* _PC_GOOL_PAGING_H_ */
