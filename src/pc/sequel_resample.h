#ifndef _PC_SEQUEL_RESAMPLE_H_
#define _PC_SEQUEL_RESAMPLE_H_

#include "common.h"
#include "ns.h"
#include "geom.h"
#include "sequel_model.h"

/*
 * a crash 2 or 3 triangle can show any three points of its texture page; crash 1's only the corners of a region 4,
 * 8, 16, 32 or 64 texels a side. one crash 1 has no region for is redrawn, stretched to the next size up, with its
 * palette, on a page of its model's own
 */
#define SEQUEL_OWN_PAGES_MAX 4
#define SEQUEL_BLOCK_ROWS    32  /* a page in blocks of 4 rows and 4 bytes, as crash 1 places regions */
#define SEQUEL_BLOCKS_ACROSS 128

typedef struct {
  tpage *page;
  uint8_t taken[SEQUEL_BLOCK_ROWS][SEQUEL_BLOCKS_ACROSS];
  uint8_t palette_taken[SEQUEL_BLOCK_ROWS * 4][16]; /* 16 colours each, in rows of blocks taken for palettes */
} sequel_own_page;

/* a triangle's texture already on one of its model's own pages */
typedef struct {
  uint8_t texture[SEQUEL_TEXTURE_SIZE];
  int uv_points[3];
  int two_sided;
  texinfo info;
} sequel_resampled;

#define SEQUEL_RESAMPLED_MAX 1024

typedef struct {
  eid_t model; /* the pages are named after it */
  int game;
  sequel_own_page pages[SEQUEL_OWN_PAGES_MAX];
  int count;
  sequel_resampled placed[SEQUEL_RESAMPLED_MAX];
  int placed_count;
} sequel_own_pages;

extern eid_t SequelOwnPageName(eid_t model, int game, int idx);
extern int SequelResample(sequel_own_pages *own, const tpage *from, const sequel_model *model,
  const sequel_triangle *tri, texinfo *info);
extern void SequelFreeOwnPages(sequel_own_pages *own);

#endif /* _PC_SEQUEL_RESAMPLE_H_ */
