#ifndef _PC_MAIN_ENTITY_H_
#define _PC_MAIN_ENTITY_H_

#include "formats/zdat.h"

/* whether entity spawns as the main object, crash in a level or what stands in for him on a title screen; there's only ever one */
extern int EntityIsMain(const zone_entity *entity);

#endif /* _PC_MAIN_ENTITY_H_ */
