/*
 * texture page pixels to 32-bit colour, shared with the launcher's model preview
 */
#include "texcopy.h"
#include "pixel.h"

/**
 * copies a rect of pixels inside a texture into a 32-bit color texture
 *
 * src        - source texture pixel buffer
 * sdim       - dimensions of source texture, or 0 for default
 * srect      - subrect of pixels to copy, or 0 for entire texture
 * dst        - destination texture pixel buffer
 * ddim       - dimensions of destination texture, or 0 if same as source texture
 * dloc       - location in destination at which to copy pixels, or 0 for (0,0)
 * clut       - generic; see below
 * clut_type  - see below
 * color_mode - color mode of the subrect of pixels in the source texture
 * semi_trans - semi-trans mode of the subrect of pixels in the source texture
 *
 * clut is generic and can be one of the following based on clut_type:
 *
 *   clut_type = 0 => no clut; clut = 0
 *   clut_type = 1 => clut is a pnt2* with the 2 dimensional location
 *                    of the clut in the source texture
 *   clut_type = 2 => clut is a direct pointer to clut data
 */
void TextureCopy(uint8_t *src, uint8_t *dst, dim2 *sdim, dim2 *ddim,
  rect2 *srect, pnt2 *dloc,
  void *clut, int clut_type, int color_mode, int semi_trans) {
  uint32_t *data, palette[256], *dst32;
  uint16_t *clut_data, *src16;
  pnt2 pnt, *clut_loc;
  dim2 dim;
  rect2 rect;
  int i, idx, si, di, x, y;

  src16 = (uint16_t*)src;
  dst32 = (uint32_t*)dst;
  if (!sdim) { /* use the defaults if no source dimensions specified */
    sdim = &dim;
    sdim->w = 1024 >> color_mode;
    sdim->h = 128;
  }
  if (!ddim) { ddim = sdim; }
  if (!srect) {
    srect = &rect;
    srect->x = 0; srect->y = 0;
    srect->dim = *sdim;
  }
  if (!dloc) {
    dloc = &pnt;
    dloc->x = 0; dloc->y = 0;
  }
  if (clut_type == 0) {
    clut = 0;
  }
  else if (clut_type == 1) {
    clut_loc = (pnt2*)clut;
    idx = (clut_loc->x*16)+(clut_loc->y*(sdim->w>>(2-color_mode)));
    clut_data = &src16[idx];
  }
  else if (clut_type == 2) {
    clut_data = (uint16_t*)clut;
  }
  switch (color_mode) {
  case 0:
    for (i=0;i<16;i++)
      palette[i] = pixel_5551_8888(clut_data[i], semi_trans);
    for (y=0;y<srect->h;y++) {
      for (x=0;x<srect->w;x++) {
        si = (srect->x+x)+(srect->y+y)*sdim->w;
        di = (dloc->x+x)+(dloc->y+y)*ddim->w;
        if (si%2) { idx = (src[si/2] >> 4) & 0xF; }
        else      { idx = (src[si/2] >> 0) & 0xF; }
        dst32[di] = palette[idx];
      }
    }
    break;
  case 1:
    for (i=0;i<256;i++)
      palette[i] = pixel_5551_8888(clut_data[i], semi_trans);
    for (y=0;y<srect->h;y++) {
      for (x=0;x<srect->w;x++) {
        si = (srect->x+x)+((srect->y+y)*sdim->w);
        di = (dloc->x+x)+((dloc->y+y)*ddim->w);
        dst32[di] = palette[src[si]];
      }
    }
    break;
  case 2:
    for (y=0;y<srect->h;y++) {
      for (x=0;x<srect->w;x++) {
        si = (srect->x+x)+(srect->y+y)*sdim->w;
        di = (dloc->x+x)+(dloc->y+y)*ddim->w;
        dst32[di] = pixel_5551_8888(src16[si], semi_trans);
      }
    }
    break;
  }
}

rect2 TextureChangedArea(rect2 changed, int has_changed, rect2 rect, dim2 within) {
  return rect;
}
