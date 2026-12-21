#include "ghost_prims.h"

void GhostPrimsClear(ghost_prims_list *list) {
  list->count = 0;
}

void GhostPrimsBegin(ghost_prims_list *list, const void *prims_tail) {
  list->next_from = static_cast<const uint8_t*>(prims_tail);
}

void GhostPrimsEnd(ghost_prims_list *list, const void *prims_tail, int opacity) {
  ghost_prims *ghost;

  if (list->count == GHOST_PRIMS_MAX) { return; }
  ghost = &list->ghosts[list->count++];
  ghost->prims_from = list->next_from;
  ghost->prims_to = static_cast<const uint8_t*>(prims_tail);
  ghost->opacity = opacity;
}

static int IsAmong(const ghost_prims *ghost, const uint8_t *prim) {
  return prim >= ghost->prims_from && prim < ghost->prims_to;
}

int GhostPrimsOpacityOf(const ghost_prims_list *list, const void *prim) {
  int i;

  for (i=0;i<list->count;i++) {
    if (IsAmong(&list->ghosts[i], static_cast<const uint8_t*>(prim)))
      return list->ghosts[i].opacity;
  }
  return GHOST_PRIMS_NONE;
}
