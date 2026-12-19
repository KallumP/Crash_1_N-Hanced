#include "widescreen.h"
#include "settings.h"
#include "ns.h"
#include "gfx/soft.h"
#include "gfx/gldepth.h"
#include "titlepair.h"

extern ns_struct ns;
extern sw_transform_struct params;

int WidescreenGameApplies(void) {
  return ns.ldat && WidescreenApplies(game_settings.widescreen, ns.ldat->lid);
}

void WidescreenGameDrawEveryPolygon(void) {
  if (WidescreenGameApplies()) { SwDrawEveryPolygon(&params, GL_DEPTH_NEAR); }
}

void WidescreenGameDrawSortListsAgain(void) {
  if (WidescreenGameApplies()) { SwDrawSortLists(&params); }
}

/* moved for the draw, then back where its code keeps it */
void WidescreenGameTransform(gool_object *obj) {
  int32_t kept_x;

  if (!WidescreenKeepsHudOffScreen(WidescreenGameApplies(), obj->status_b)) {
    TitlePairTransform(obj);
    return;
  }
  kept_x = obj->trans.x;
  obj->trans.x = WidescreenKeepOffScreen(kept_x);
  TitlePairTransform(obj);
  obj->trans.x = kept_x;
}
