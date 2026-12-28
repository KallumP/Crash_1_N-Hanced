#ifndef _PC_MAIN_ENTITY_H_
#define _PC_MAIN_ENTITY_H_

#include "formats/zdat.h"

/* whether entity spawns as the main object: crash, or what stands in for him on a title screen */
extern int EntityIsMain(const zone_entity *entity);

#endif /* _PC_MAIN_ENTITY_H_ */
