#ifndef _PC_PREVIEW_H_
#define _PC_PREVIEW_H_

#include "common.h"
#include "ns.h"
#include "formats/tgeo.h"
#include "formats/svtx.h"

/*
 * a model drawn outside the game (the launcher's model picker): a frame of it as triangles, each with its corners
 * where the frame has them, its colours, and where its texture is in its texture page
 */

/* which pixels a texture page shows: its colour mode and palette pick them */
typedef struct {
  eid_t tpage;
  uint8_t color_mode;
  uint8_t clut_x;
  uint8_t clut_y;
  uint8_t semi_trans;
} preview_page;

typedef struct {
  float pos[3][3];    /* its corners, in the model's units, y up */
  float uv[3][2];     /* and in its texture page, in pixels */
  uint8_t rgb[3][3];  /* their colours, 128 a texture's own */
  int textured;
  preview_page page;
} preview_tri;

extern int PreviewTriangles(const tgeo_header *header, const tgeo_polygon *polys, const svtx_frame *frame,
  preview_tri *tris, int most);

#endif /* _PC_PREVIEW_H_ */
