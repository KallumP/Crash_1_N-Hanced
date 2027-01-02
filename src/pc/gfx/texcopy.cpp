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

  src16 = reinterpret_cast<uint16_t*>(src);
  dst32 = reinterpret_cast<uint32_t*>(dst);
  if (!sdim) { /* use the defaults if no source dimensions specified */
    sdim = &dim;
    sdim->w = 1024 >> color_mode;
    sdim->h = 128;
  }
  if (!ddim) { ddim = sdim; }
  if (!srect) {
    srect = &rect;
    srect->x = 0; srect->y = 0;
    srect->dimension = *sdim;
  }
  if (!dloc) {
    dloc = &pnt;
    dloc->x = 0; dloc->y = 0;
  }
  if (clut_type == 0) {
    clut = 0;
  }
  else if (clut_type == 1) {
    clut_loc = static_cast<pnt2*>(clut);
    idx = (clut_loc->x*16)+(clut_loc->y*(sdim->w>>(2-color_mode)));
    clut_data = &src16[idx];
  }
  else if (clut_type == 2) {
    clut_data = static_cast<uint16_t*>(clut);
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

/* the part of an atlas to upload, grown to take in rect; a texinfo can give a rect past its atlas, so it's cut to it */
rect2 TextureChangedArea(rect2 changed, int has_changed, rect2 rect, dim2 within) {
  int32_t x1, y1, x2, y2;
  rect2 area;

  x1 = rect.x;
  y1 = rect.y;
  x2 = rect.x + (int32_t)rect.w;
  y2 = rect.y + (int32_t)rect.h;
  if (has_changed) {
    x1 = min(x1, changed.x);
    y1 = min(y1, changed.y);
    x2 = max(x2, changed.x + (int32_t)changed.w);
    y2 = max(y2, changed.y + (int32_t)changed.h);
  }
  area.x = limit(x1, 0, (int32_t)within.w);
  area.y = limit(y1, 0, (int32_t)within.h);
  area.w = limit(x2, area.x, (int32_t)within.w) - area.x;
  area.h = limit(y2, area.y, (int32_t)within.h) - area.y;
  return area;
}
