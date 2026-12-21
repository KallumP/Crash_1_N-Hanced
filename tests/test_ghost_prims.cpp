#include "utest.h"
#include "pc/gfx/ghost_prims.h"

#define OPACITY 150

static uint8_t prims[64];

static ghost_prims_list GhostOfPrims(int from, int to) {
  ghost_prims_list list = {};

  GhostPrimsBegin(&list, &prims[from]);
  GhostPrimsEnd(&list, &prims[to], OPACITY);
  return list;
}

UTEST(ghost_prims, a_prim_drawn_for_a_ghost_takes_his_opacity) {
  ghost_prims_list list = GhostOfPrims(8, 16);

  ASSERT_EQ(OPACITY, GhostPrimsOpacityOf(&list, &prims[8]));
}

UTEST(ghost_prims, a_prim_drawn_after_a_ghost_isnt_his) {
  ghost_prims_list list = GhostOfPrims(8, 16);

  ASSERT_EQ(GHOST_PRIMS_NONE, GhostPrimsOpacityOf(&list, &prims[16]));
}

UTEST(ghost_prims, a_prim_drawn_before_a_ghost_isnt_his) {
  ghost_prims_list list = GhostOfPrims(8, 16);

  ASSERT_EQ(GHOST_PRIMS_NONE, GhostPrimsOpacityOf(&list, &prims[7]));
}

UTEST(ghost_prims, a_ghost_past_the_most_kept_isnt_kept) {
  ghost_prims_list list = {};
  int i;

  for (i=0;i<=GHOST_PRIMS_MAX;i++) {
    GhostPrimsBegin(&list, &prims[i]);
    GhostPrimsEnd(&list, &prims[i+1], OPACITY);
  }
  ASSERT_EQ(GHOST_PRIMS_NONE, GhostPrimsOpacityOf(&list, &prims[GHOST_PRIMS_MAX]));
}

UTEST(ghost_prims, a_cleared_list_has_no_ghosts) {
  ghost_prims_list list = GhostOfPrims(8, 16);

  GhostPrimsClear(&list);
  ASSERT_EQ(GHOST_PRIMS_NONE, GhostPrimsOpacityOf(&list, &prims[8]));
}
