#ifndef _PC_SHADOW_OUTLINE_H_
#define _PC_SHADOW_OUTLINE_H_

#include "common.h"
#include "geom.h"
#include "formats/tgeo.h"
#include "formats/svtx.h"

/*
 * a player's shadow outlined in yellow while he's in the air (the shadow_outline setting), to show where he'll land:
 * a yellow ring round the shadow's middle, in its plane
 */
#define SHADOW_OUTLINE_CODE  "ShadC" /* the shadow's object */
#define SHADOW_OUTLINE_SEGMENTS 16  /* round the ring */
#define SHADOW_OUTLINE_RING_VERTICES (2 * SHADOW_OUTLINE_SEGMENTS) /* an inner and an outer each */
#define SHADOW_OUTLINE_RING_POLYS    (2 * SHADOW_OUTLINE_SEGMENTS)
#define SHADOW_OUTLINE_INNER 66      /* the ring's inside, a percentage of the way to the shadow's corners */
#define SHADOW_OUTLINE_OUTER 80      /* and its outside: the shadow's blob fades out before its corners */
#define SHADOW_OUTLINE_R     0xFF
#define SHADOW_OUTLINE_G     0xD8
#define SHADOW_OUTLINE_B     0x00

extern int ShadowOutlined(int setting_on, const char *code, int of_player, int on_floor);
extern void ShadowOutlineRing(const svtx_frame *shadow, svtx_frame *ring, tgeo_polygon *polys);
extern void ShadowOutlineHeader(tgeo_header *header, int32_t scale);

struct _entry;
struct _gool_object;
extern void ShadowOutlineDraw(struct _entry *svtx, int frame_idx, void *ot, struct _gool_object *obj);

#endif /* _PC_SHADOW_OUTLINE_H_ */
