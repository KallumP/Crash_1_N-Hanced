#ifndef _TEXCOPY_H_
#define _TEXCOPY_H_

#include "common.h"
#include "geom.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void TextureCopy(uint8_t *src, uint8_t *dst, dim2 *sdim, dim2 *ddim,
  rect2 *srect, pnt2 *dloc,
  void *clut, int clut_type, int color_mode, int semi_trans);

extern rect2 TextureChangedArea(rect2 changed, int has_changed, rect2 rect, dim2 within);

#ifdef __cplusplus
}
#endif

#endif /* _TEXCOPY_H_ */
