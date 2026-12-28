#ifndef _PC_GFX_PICTURECULL_H_
#define _PC_GFX_PICTURECULL_H_

#include <math.h>
#include "geom.h"

/*
 * what of the level can't show in the picture (pc). seen from a player's
 * look (firstperson.h) the whole level is there to draw, most of it off the
 * picture or too small to see: leaving that out changes nothing on screen
 */
#define PICTURE_CULL_ROWS 240

/* how far the picture reaches each side of the screen's middle */
typedef struct {
  int32_t x;
  int32_t y;
} picture_half;

typedef struct {
  vec middle; /* in camera space */
  int32_t radius;
} picture_sphere;

/* whether a flat polygon with these screen corners is wholly past one side of the picture */
static inline int PictureMissesPolygon(const vec *seen, int count, const picture_half *half) {
  return 0;
}

/* whether a triangle's screen corners are in a line, as a small one's far off are: it covers no pixels */
static inline int PictureTriangleIsFlat(const vec *a, const vec *b, const vec *c) {
  return 0;
}

/* whether a sphere is wholly outside what a side of the picture takes in: half of it, proj from the eye */
static inline int PictureSideMissesSphere(int32_t across, int32_t depth, int32_t radius, int32_t half, int32_t proj) {
  return 0;
}

static inline int PictureMissesSphere(const picture_sphere *sphere, const picture_half *half, int32_t proj) {
  return 0;
}

#endif /* _PC_GFX_PICTURECULL_H_ */
