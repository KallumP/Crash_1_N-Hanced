#ifndef _PC_GFX_GLSTENCIL_H_
#define _PC_GFX_GLSTENCIL_H_

#include "glprim.h"

/* in a custom level the stencil buffer is 1 where a model is nearest, and 0 where the level is */
typedef enum {
  GL_STENCIL_UNUSED,
  GL_STENCIL_MARKS_MODEL,
  GL_STENCIL_MARKS_LEVEL,
  GL_STENCIL_OFF_MODELS, /* drawn only where no model is */
  GL_STENCIL_ON_MODELS
} gl_stencil_use;

/* writes_depth: see through tris don't, and mark nothing */
static inline gl_stencil_use GLStencilUseOf(int flags, int writes_depth) {
  return GL_STENCIL_UNUSED;
}

#endif /* _PC_GFX_GLSTENCIL_H_ */
