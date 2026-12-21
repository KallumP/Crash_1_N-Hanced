#ifndef _PC_GFX_GHOST_PRIMS_H_
#define _PC_GFX_GHOST_PRIMS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* a waiting player each, in a game frame and in a frame drawn between */
#define GHOST_PRIMS_MAX 4
#define GHOST_PRIMS_NONE -1 /* the opacity of a prim that isn't a ghost's */

typedef struct {
  const uint8_t *prims_from, *prims_to;
  int opacity;
} ghost_prims;

typedef struct {
  ghost_prims ghosts[GHOST_PRIMS_MAX];
  int count;
  const uint8_t *next_from;
} ghost_prims_list;

extern void GhostPrimsClear(ghost_prims_list *list);
extern void GhostPrimsBegin(ghost_prims_list *list, const void *prims_tail);
extern void GhostPrimsEnd(ghost_prims_list *list, const void *prims_tail, int opacity);
extern int GhostPrimsOpacityOf(const ghost_prims_list *list, const void *prim);

#ifdef __cplusplus
}
#endif

#endif /* _PC_GFX_GHOST_PRIMS_H_ */
