#include "widescreen.h"
#include "playablelevel.h"

int WidescreenApplies(int setting_on, int lid) {
  return setting_on && IsPlayableLevel(lid);
}
