#include "widescreen.h"
#include "settings.h"
#include "ns.h"
#include "gfx/soft.h"
#include "gfx/gldepth.h"
#include "titlepair.h"
#include "levelendpair.h"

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

static void WidescreenGameFitToPicture(gool_object *obj) {
  int wide_level;

  wide_level = WidescreenGameApplies();
  if (WidescreenKeepsHudOffScreen(wide_level, obj->status_b))
    obj->trans.x = WidescreenKeepOffScreen(obj->trans.x);
  if (WidescreenStretchesOnScreen(wide_level, obj->global->eid, obj->status_b))
    obj->scale.x = WidescreenStretchX(obj->scale.x, params.picture_columns);
}

static void WidescreenGameDrawPlaced(gool_object *obj) {
  if (LevelEndPairIsUp()) {
    LevelEndPairTransform(obj);
    return;
  }
  TitlePairTransform(obj);
}

/* moved and stretched for the draw, then back where its code keeps it */
void WidescreenGameTransform(gool_object *obj) {
  int32_t kept_x, kept_scale_x;

  kept_x = obj->trans.x;
  kept_scale_x = obj->scale.x;
  WidescreenGameFitToPicture(obj);
  WidescreenGameDrawPlaced(obj);
  obj->trans.x = kept_x;
  obj->scale.x = kept_scale_x;
}
