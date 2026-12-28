#ifndef _GL_H_
#define _GL_H_

#include "common.h"
#include "geom.h"
#include "pcgfx.h"

/* in bytes, of each of the two buffers polygons go through to be drawn */
#define GL_PRIMS_SIZE 0x2000000

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint8_t keys[512];
  vec2 mouse;
  int click;
  rect2 window;
  rect2 screen;
} gl_input;

typedef struct {
  void (*pre_update)();
  void (*post_update)();
  int (*ext_supported)(const char*);
  void *(*proc_addr)(const char*);
  void (*input)(gl_input*);
  void (*drawable_size)(int *w, int *h); /* the window's size in pixels, to draw into */
} gl_callbacks;

typedef struct {
  void *prims_head;
  void *prims_tail;
  uint32_t draw_stamp;
  uint32_t sync_stamp;
  uint32_t ticks_per_frame;
  void *ot[2048];
  vec2 draw_clip;
} gl_context;

extern int GLInit(gl_callbacks *callbacks);
extern int GLKill();
extern int GLSetupPrims();
extern void GLResetPrims(gl_context *gc);
extern void GLDrawRect(int x, int y, int w, int h, int r, int g, int b);
extern void GLDrawOverlay(int brightness);
extern void GLDrawImage(dim2 *dim, uint8_t *buf, pnt2 *loc);
extern void GLShowImage(dim2 *dim, uint8_t *buf);
extern void **GLGetPrimsTail();
extern void GLGhostBegin();
extern void GLGhostEnd(int opacity);
extern void GLResetOT(void *ot, int len);
extern void GLClear();
extern void GLFillSky();
extern void GLUpdate();
extern void GLSetTweenDraw(void (*draw)(int32_t alpha));
extern int GLCreateTexture(dim2 dim, uint8_t *buf);
extern int GLCreatePictureTexture(dim2 dim, uint8_t *buf);
extern void GLDrawPicture(int texid, rect2 *at);

#ifdef __cplusplus
}
#endif

#endif /* _GL_H_ */
