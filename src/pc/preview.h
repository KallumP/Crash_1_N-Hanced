#ifndef _PC_PREVIEW_H_
#define _PC_PREVIEW_H_

#include "common.h"
#include "ns.h"
#include "formats/tgeo.h"
#include "formats/svtx.h"

#ifdef __cplusplus
extern "C" {
#endif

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
  int coloured, preview_tri *tris, int most);

extern int PreviewSprite(const texinfo2 *info, eid_t tpage, preview_tri tris[2]);

/* the model's middle and the most across it is (its bounds' diagonal), to fit it in a preview */
typedef struct {
  float middle[3];
  float side;
} preview_view;

#define PREVIEW_FILL 1.8f /* the most across a model is fitted to this, of a preview 2 across (-1 to 1) */
#define PREVIEW_LEAN 0xC0 /* a preview leans its model down this far (of 0x1000), to show a crate's top */

extern preview_view PreviewFit(const preview_tri *tris, int count);
extern void PreviewViewPoint(const preview_view *view, const float pos[3], uint32_t turn, uint32_t lean, float out[3]);

#ifdef __cplusplus
}
#endif

#endif /* _PC_PREVIEW_H_ */
