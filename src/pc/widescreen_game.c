/*
 * widescreen in the game. see widescreen.h
 */
#include "widescreen.h"
#include "settings.h"
#include "ns.h"
#include "gfx/soft.h"
#include "gfx/gldepth.h"

extern ns_struct ns;
extern sw_transform_struct params;

int WidescreenGameApplies(void) {
  return ns.ldat && WidescreenApplies(game_settings.widescreen, ns.ldat->lid);
}

void WidescreenGameDrawEveryPolygon(void) {
  if (WidescreenGameApplies()) { params.near_clip = GL_DEPTH_NEAR; }
}

void WidescreenGameDrawSortListsAgain(void) {
  if (WidescreenGameApplies()) { params.near_clip = 0; }
}
