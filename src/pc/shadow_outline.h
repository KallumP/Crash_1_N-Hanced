#ifndef _PC_SHADOW_OUTLINE_H_
#define _PC_SHADOW_OUTLINE_H_

#include "common.h"
#include "geom.h"
#include "formats/tgeo.h"

/*
 * a player's shadow outlined in yellow while he's in the air (the shadow_outline setting), to show where he'll land:
 * the shadow drawn again a quarter bigger behind itself, taking just the blue out of the floor, leaving it yellow
 */
#define SHADOW_OUTLINE_CODE  "ShadC" /* the shadow's object */
#define SHADOW_OUTLINE_BLUE  0x7F    /* the blue it takes out of the floor (a texture's own colour at 0x80) */

extern int ShadowOutlined(int setting_on, const char *code, int of_player, int on_floor);
extern void ShadowOutlineScale(vec *scale);
extern void ShadowOutlineTint(tgeo_texinfo *info);

struct _entry;
struct _gool_object;
extern void ShadowOutlineDraw(struct _entry *svtx, int frame_idx, void *ot, struct _gool_object *obj);

#endif /* _PC_SHADOW_OUTLINE_H_ */
