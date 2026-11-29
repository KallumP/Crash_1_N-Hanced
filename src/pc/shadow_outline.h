#ifndef _PC_SHADOW_OUTLINE_H_
#define _PC_SHADOW_OUTLINE_H_

#include "common.h"
#include "geom.h"
#include "formats/tgeo.h"

/*
 * a player's shadow outlined in yellow while he's in the air (the shadow_outline setting), to show where he'll land:
 * the shadow drawn again a quarter bigger behind itself, as yellow light added to the floor
 */
#define SHADOW_OUTLINE_CODE  "ShadC" /* the shadow's object */
#define SHADOW_OUTLINE_R     0x80    /* a texture's own colour at 0x80 */
#define SHADOW_OUTLINE_G     0x70
#define SHADOW_OUTLINE_B     0x00
#define SHADOW_OUTLINE_BLEND 1       /* added to what's behind */

extern int ShadowOutlined(int setting_on, const char *code, int of_player, int on_floor);
extern void ShadowOutlineScale(vec *scale);
extern void ShadowOutlineTint(tgeo_texinfo *info);

#endif /* _PC_SHADOW_OUTLINE_H_ */
