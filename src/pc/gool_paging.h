#ifndef _PC_GOOL_PAGING_H_
#define _PC_GOOL_PAGING_H_

#include "gool.h"

/* a GOOL program's paging instruction: open or close an entry's pages, or ask about them */
extern void GoolPagingOp(gool_object *obj, int sop, uint32_t *arg);

#endif /* _PC_GOOL_PAGING_H_ */
