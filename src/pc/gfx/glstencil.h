#ifndef _PC_GFX_GLSTENCIL_H_
#define _PC_GFX_GLSTENCIL_H_

#include "gldepth.h"

/* in a custom level the stencil buffer is 1 where a model was drawn last, and 0 where the level was */
typedef enum {
  GL_STENCIL_UNUSED,
  GL_STENCIL_MARKS_MODEL,
  GL_STENCIL_MARKS_LEVEL,
  GL_STENCIL_OFF_MODELS, /* drawn only where no model is */
  GL_STENCIL_ON_MODELS
} gl_stencil_use;

/* see-through tris mark nothing */
static inline gl_stencil_use GLStencilUseOf(int flags) {
  if (flags & GL_PRIM_SHADOW_ON_FLOOR) { return GL_STENCIL_OFF_MODELS; }
  if (flags & GL_PRIM_SHADOW_ON_MODELS) { return GL_STENCIL_ON_MODELS; }
  if (GLPrimLevelCanWriteDepth(flags)) { return GL_STENCIL_MARKS_LEVEL; }
  if (GLPrimWritesDepth(flags)) { return GL_STENCIL_MARKS_MODEL; }
  return GL_STENCIL_UNUSED;
}

static inline int GLStencilIsMarked(gl_stencil_use use) {
  return use == GL_STENCIL_MARKS_MODEL || use == GL_STENCIL_MARKS_LEVEL;
}

#endif /* _PC_GFX_GLSTENCIL_H_ */
