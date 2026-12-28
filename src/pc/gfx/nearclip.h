#ifndef _PC_GFX_NEARCLIP_H_
#define _PC_GFX_NEARCLIP_H_

#include "geom.h"

/*
 * a world triangle cut off at a near plane in front of the eye (pc). the
 * game's own camera never has the level beside or behind it, and the gte
 * pushes a corner that is to the edge of the screen (see gte.h). seen from a
 * player's look (firstperson.h) the level is all round, so its triangles are
 * cut off in camera space, before they're projected: nothing behind the eye
 * is drawn, and one crossing the plane keeps the part in front
 */
#define NEAR_CLIP_VERTICES_MAX 4 /* a triangle with one corner cut off */

/* a corner in camera space (z its depth), with what's drawn at it */
typedef struct {
  vec pos;
  rgb8 color;
  fvec uv;
} near_clip_vertex;

static inline int NearClipKeeps(const near_clip_vertex *corner, int32_t near) {
  return corner->pos.z >= near;
}

static inline int32_t NearClipLerp(int32_t a, int32_t b, float t) {
  return a + (int32_t)((float)(b - a) * t);
}

/* where the edge from a to b crosses the near plane */
static inline near_clip_vertex NearClipCrossing(
  const near_clip_vertex *a,
  const near_clip_vertex *b,
  int32_t near) {
  near_clip_vertex crossing;
  float t;
  int i;

  t = (float)(near - a->pos.z) / (float)(b->pos.z - a->pos.z);
  for (i=0;i<3;i++) {
    crossing.pos.c[i] = NearClipLerp(a->pos.c[i], b->pos.c[i], t);
    crossing.color.c[i] = (uint8_t)NearClipLerp(a->color.c[i], b->color.c[i], t);
    crossing.uv.c[i] = a->uv.c[i] + (b->uv.c[i] - a->uv.c[i]) * t;
  }
  crossing.pos.z = near;
  return crossing;
}

/*
 * the part of a triangle at or past the near plane: its corners, in order,
 * into out (room for NEAR_CLIP_VERTICES_MAX). returns how many: 0 with
 * none of it left, else 3 or 4, a fan from the first
 */
static inline int NearClipTriangle(
  const near_clip_vertex *in,
  int32_t near,
  near_clip_vertex *out) {
  const near_clip_vertex *corner, *next;
  int i, count;

  count = 0;
  for (i=0;i<3;i++) {
    corner = &in[i];
    next = &in[(i+1)%3];
    if (NearClipKeeps(corner, near)) { out[count++] = *corner; }
    if (NearClipKeeps(corner, near) != NearClipKeeps(next, near))
      out[count++] = NearClipCrossing(corner, next, near);
  }
  return count;
}

/*
 * where on the screen a point past the near plane is seen, proj from the eye;
 * z stays its depth. the biggest level's furthest point times proj fits in 32
 * bits, and dividing 64 is several times slower in a 32 bit program
 */
static inline vec NearClipProject(const vec *pos, int32_t proj, const vec2 *screen) {
  vec seen;

  seen.x = screen->x + pos->x * proj / pos->z;
  seen.y = screen->y + pos->y * proj / pos->z;
  seen.z = pos->z;
  return seen;
}

#endif /* _PC_GFX_NEARCLIP_H_ */
