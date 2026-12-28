#ifndef _PC_GOOL_LINK_H_
#define _PC_GOOL_LINK_H_

#include "gool.h"

/* a script can use a link that isn't set yet: the ps1 reads or writes low memory, a pc crashes */
extern uint32_t GoolLinkRegister(const gool_object *link, uint32_t register_idx);
extern void GoolLinkSetRegister(gool_object *link, uint32_t register_idx, uint32_t value);
extern uint32_t GoolLinkColor(const gool_object *link, uint32_t color_idx);
extern void GoolLinkSetColor(gool_object *link, uint32_t color_idx, uint32_t value);

#endif /* _PC_GOOL_LINK_H_ */
