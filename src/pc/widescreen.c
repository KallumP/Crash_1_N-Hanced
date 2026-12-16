/*
 * widescreen: which screens are wide. see widescreen.h
 */
#include "widescreen.h"
#include "coop.h"

int WidescreenApplies(int setting_on, int lid) {
  return setting_on && CoopLevelShowsOutfits(lid);
}
