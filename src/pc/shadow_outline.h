#ifndef _PC_SHADOW_OUTLINE_H_
#define _PC_SHADOW_OUTLINE_H_

#include "common.h"
#include "geom.h"
#include "formats/tgeo.h"
#include "formats/svtx.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * a player's shadow outlined in yellow (the shadow_outline setting), to show where he'll land: a faint yellow ring
 * round the shadow's middle, in its plane
 */
#define SHADOW_OUTLINE_CODE  "ShadC" /* the shadow's object */
#define SHADOW_OUTLINE_SEGMENTS 16  /* round the ring */
#define SHADOW_OUTLINE_RING_VERTICES (2 * SHADOW_OUTLINE_SEGMENTS) /* an inner and an outer each */
#define SHADOW_OUTLINE_RING_POLYS    (2 * SHADOW_OUTLINE_SEGMENTS)
#define SHADOW_OUTLINE_INNER 45      /* the ring's inside, a percentage of the way to the shadow's corners */
#define SHADOW_OUTLINE_OUTER 52      /* and its outside: a thin line round the blob, which fades out well before them */
#define SHADOW_OUTLINE_R     0x60    /* added to the floor, so dim: a faint yellow */
#define SHADOW_OUTLINE_G     0x50
#define SHADOW_OUTLINE_B     0x00
#define SHADOW_OUTLINE_BLEND 1       /* added to what's behind */

extern int ShadowOutlined(int setting_on, const char *code, int of_player);
extern void ShadowOutlineRing(const svtx_frame *shadow, svtx_frame *ring, tgeo_polygon *polys);
extern void ShadowOutlineHeader(tgeo_header *header, int32_t scale);

struct _entry;
struct _gool_object;
extern void ShadowOutlineDraw(struct _entry *svtx, int frame_idx, void *ot, struct _gool_object *obj);

#ifdef __cplusplus
}
#endif

#endif /* _PC_SHADOW_OUTLINE_H_ */
