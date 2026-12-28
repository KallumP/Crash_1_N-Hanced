#ifndef _PC_GOOL_LINK_H_
#define _PC_GOOL_LINK_H_

#include "gool.h"

/* a script can read from a link that isn't set yet: the ps1 reads whatever is in low memory, a pc crashes */
extern uint32_t GoolLinkRegister(const gool_object *link, uint32_t register_idx);

#endif /* _PC_GOOL_LINK_H_ */
