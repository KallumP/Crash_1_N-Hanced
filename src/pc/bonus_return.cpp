#include "bonus_return.h"

static int IsHud(gool_object *obj) {
  return obj->global->eid == GOOL_HUD_EXEC_EID;
}

vec BonusReturnSpot(gool_object *saver, vec saved_spot, vec token_spot) {
  if (IsHud(saver)) { return token_spot; }
  return saved_spot;
}
