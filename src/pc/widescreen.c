/*
 * widescreen: which screens are wide. see widescreen.h
 */
#include "widescreen.h"
#include "playedlevel.h"

int WidescreenApplies(int setting_on, int lid) {
  return setting_on && IsPlayedLevel(lid);
}
