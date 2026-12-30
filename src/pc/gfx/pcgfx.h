#ifndef _PC_GFX_H_
#define _PC_GFX_H_

#include "geom.h"

/* gfx primitive types */
#define PRIM_NEXT(p) reinterpret_cast<prim_struct*>(reinterpret_cast<uintptr_t>((p)->next) & ~3)
#define PRIM_SETNEXT(p,n) { \
int type; prim_struct *prim; \
prim = p; \
type = prim->type; \
prim->next = n; \
prim->type = type; \
}

#define prim_struct_FIELDS \
  union { \
    void *next; \
    struct { \
      unsigned int type:2; \
      unsigned int :30; \
    }; \
  };
typedef struct { prim_struct_FIELDS } prim_struct;

typedef struct {
  EMBED(prim_struct);
  vec verts[3];
  rgba colors[3];
  fvec uvs[3];
  int texid;
  int flags;
} poly3i;
LAYOUT_SIZE(poly3i, 132);
LAYOUT_AT(poly3i, next, 0);

typedef struct {
  EMBED(prim_struct);
  vec verts[4];
  rgba colors[4];
  fvec uvs[4];
  int texid;
  int flags;
} poly4i;
LAYOUT_SIZE(poly4i, 172);
LAYOUT_AT(poly4i, next, 0);

#endif /* _PC_GFX_H_ */
