#ifndef _PC_LEVELENDPAIR_H_
#define _PC_LEVELENDPAIR_H_

#include "common.h"
#include "geom.h"
#include "gool.h"
#include "mapfollow.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * co-op on the level end screen (pc): both players on player one's pedestal, player two as his
 * follower (mapfollow.h). the other pedestal is behind the screen's text, and on this one each
 * missed box falls on both. its camera is fixed, so the gap is in world units as seen from it
 */
#define LEVEL_END_PAIR_GAP 0x16000 /* shoulder to shoulder, with both on the pedestal */

extern map_trail_spot LevelEndPairSpotBeside(vec trans, ang rot);
extern vec LevelEndPairShownAt(vec trans);

extern int LevelEndPairIsUp();
extern void LevelEndPairTransform(gool_object *obj);

#ifdef __cplusplus
}
#endif

#endif /* _PC_LEVELENDPAIR_H_ */
