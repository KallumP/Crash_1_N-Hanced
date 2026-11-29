#ifndef _PC_GFX_TEXMEMO_H_
#define _PC_GFX_TEXMEMO_H_

#include "common.h"
#include "geom.h"

/*
 * each level polygon's texture (its atlas and uvs), looked up once instead of every frame (pc): by its world and
 * index, checked against a key (its texture info and page) and the texture cache's generation, as the cache empties
 * itself when its pages change
 */
#define TEXTURE_MEMO_WORLDS   8    /* a zone's worlds */
#define TEXTURE_MEMO_POLYGONS 4096 /* a world's polygons (12 bit indices) */

typedef struct {
  uint32_t key;
  uint32_t generation;
  int texid;
  fvec uvs[3];
  int kept;
} texture_memo_entry;

typedef struct {
  texture_memo_entry entries[TEXTURE_MEMO_WORLDS][TEXTURE_MEMO_POLYGONS];
} texture_memo;

extern void TextureMemoForget(texture_memo *memo);
extern void TextureMemoKeep(texture_memo *memo, int world, int polygon, uint32_t key, uint32_t generation, int texid,
  const fvec uvs[3]);
extern int TextureMemoFind(const texture_memo *memo, int world, int polygon, uint32_t key, uint32_t generation,
  int *texid, fvec uvs[3]);

#endif /* _PC_GFX_TEXMEMO_H_ */
