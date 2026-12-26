#ifndef _PC_FIRST_ZONE_H_
#define _PC_FIRST_ZONE_H_

#include "common.h"
#include "ns.h"

/*
 * an open checkpoint box adds itself to the box count when it spawns in the
 * first zone after a respawn, as the respawn set the count to 0. crossing a
 * zone's edge later can spawn it again, when it's already counted
 */
extern int FirstZoneLasts(int was_first, const entry *from, const entry *to);

#endif /* _PC_FIRST_ZONE_H_ */
