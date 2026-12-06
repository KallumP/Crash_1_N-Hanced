#ifndef _PC_GFX_MODELCULL_H_
#define _PC_GFX_MODELCULL_H_

#include <stdint.h>

/*
 * which side of a model's polygon is seen (pc). ndot is how its corners go
 * round on screen; its sign against cull_face's says which side that is, and
 * the game doesn't draw one seen from behind. models are made for the game's
 * own camera, though: a crate has no back. seen through a player's eyes
 * (firstperson.h) a polygon is drawn from behind too, so the inside of a
 * crate's front stands in for the back it hasn't got
 */
static inline int ModelPolygonSeenFromBehind(int32_t ndot, int32_t cull_face) {
  return ndot == 0 || (ndot ^ cull_face) < 0;
}

/* for a polygon seen from behind */
static inline int ModelPolygonDrawnFromBehind(int32_t ndot, int through_eye) {
  return through_eye && ndot != 0;
}

#endif /* _PC_GFX_MODELCULL_H_ */
