#ifndef _TEX_H_
#define _TEX_H_

#include "common.h"
#include "geom.h"
#include "ns.h"
#include "pcgfx.h"
#include "pc/outfit.h"
#include "texcopy.h"

typedef int (*tex_create_callback_t)(dim2, uint8_t*);
typedef void (*tex_delete_callback_t)(int);
typedef void (*tex_subimage_callback_t)(int, rect2, uint8_t*);

extern void TexturesInit(tex_create_callback_t create,
  tex_delete_callback_t delete, tex_subimage_callback_t subimage);
extern void TexturesKill();
extern void TexturesUpdate();
extern int TextureId();
extern int TextureLoad(texinfo *texinfo, fvec(*uvs)[4]);
extern uint32_t texture_generation;

/* a and b draw the same pixels: their polygons' tint and culling don't matter */
static inline int TexturesShareRegion(const texinfo *a, const texinfo *b) {
  return a->tpage == b->tpage && a->clut_x == b->clut_x && a->clut_y == b->clut_y
    && a->semi_trans == b->semi_trans && a->color_mode == b->color_mode && a->uv_idx == b->uv_idx
    && a->segment == b->segment && a->offs_x == b->offs_x && a->offs_y == b->offs_y;
}
/* uv_idx times an odd number gives each of a corner's regions its own slot, so a lookup takes about one step */
static inline uint32_t TextureRegionHash(const texinfo *texinfo) {
  uint32_t corner;

  corner = texinfo->color_mode<<12|texinfo->segment<<10|texinfo->offs_x<<5|texinfo->offs_y;
  return (corner ^ (texinfo->uv_idx*0x2F1)) & 0x7FFF;
}
extern int TextureLoadForOutfit(texinfo *texinfo, fvec(*uvs)[4], const crash_outfit *outfit);
extern void TexturePageChanged(eid_t eid);
// extern int TexturePageGlobal(tpage *tpage);
#endif /* _TEX_H_ */
