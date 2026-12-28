#ifndef _PC_GFX_PICTURECULL_H_
#define _PC_GFX_PICTURECULL_H_

#include "geom.h"
#include "nearclip.h"
#include "pc/screen_fit.h"

/*
 * what of the level can't show in the picture (pc). seen from a player's
 * look (firstperson.h) the whole level is there to draw, most of it off the
 * picture or too small to see: leaving that out changes nothing on screen
 */
/* how far the picture reaches each side of the screen's middle */
typedef struct {
  int32_t x;
  int32_t y;
} picture_half;

static inline picture_half PictureHalf(int columns) {
  picture_half half;

  half.x = columns / 2;
  half.y = PICTURE_ROWS / 2;
  return half;
}

typedef struct {
  vec middle; /* in camera space */
  int32_t radius;
} picture_sphere;

/* whether a flat polygon with these screen corners is wholly past one side of the picture */
static inline int PictureMissesPolygon(const vec *seen, int count, const picture_half *half) {
  int i, left, right, above, below;

  left = right = above = below = 0;
  for (i=0;i<count;i++) {
    left += seen[i].x < -half->x;
    right += seen[i].x > half->x;
    above += seen[i].y < -half->y;
    below += seen[i].y > half->y;
  }
  return left == count || right == count || above == count || below == count;
}

/* whether a triangle's screen corners are in a line, as a small one's far off are: it covers no pixels */
static inline int PictureTriangleCoversNothing(const vec *a, const vec *b, const vec *c) {
  return (int64_t)(b->x - a->x) * (c->y - a->y) == (int64_t)(c->x - a->x) * (b->y - a->y);
}

/* whether a sphere is wholly outside what a side of the picture takes in: half of it, proj from the eye */
static inline int PictureSideMissesSphere(int32_t across, int32_t depth, int32_t radius, int32_t half, int32_t proj) {
  double past_side, side_squared;

  past_side = (double)abs(across) * proj - (double)depth * half;
  side_squared = (double)proj * proj + (double)half * half;
  return past_side > 0 && past_side * past_side > (double)radius * radius * side_squared;
}

static inline int PictureMissesSphere(const picture_sphere *sphere, const picture_half *half, int32_t proj) {
  const vec *middle = &sphere->middle;

  return middle->z < -sphere->radius
    || PictureSideMissesSphere(middle->x, middle->z, sphere->radius, half->x, proj)
    || PictureSideMissesSphere(middle->y, middle->z, sphere->radius, half->y, proj);
}

/* what of the space in front of the eye the picture shows */
typedef struct {
  picture_half half;
  int32_t near_clip;
  int32_t depth_max;
  int32_t proj;
  vec2 screen;
} picture_view;

static inline int PictureHidesTriangle(const vec *corners, const picture_view *view) {
  vec seen[3];
  int i, too_deep;

  too_deep = 0;
  for (i=0;i<3;i++) {
    if (corners[i].z < view->near_clip) { return 0; } /* where it's seen isn't known until it's cut */
    too_deep += corners[i].z > view->depth_max;
    seen[i] = NearClipProject(&corners[i], view->proj, &view->screen);
  }
  return too_deep == 3
    || PictureMissesPolygon(seen, 3, &view->half)
    || PictureTriangleCoversNothing(&seen[0], &seen[1], &seen[2]);
}

#endif /* _PC_GFX_PICTURECULL_H_ */
