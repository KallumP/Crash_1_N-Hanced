#include "title_map.h"

/* Whole Hog's path goes stop 15 -> 50 -> 51 -> back to 15, all on island 2 */
#define WHOLE_HOG_MAP_LEVEL  50

const char *TitleMapZone(int map_level) {
  if (map_level == NO_MAP_LEVEL || map_level < 9) { return "1a_pZ"; }
  if (map_level == 9) { return "1e_pZ"; }
  if (map_level < 18 || map_level >= WHOLE_HOG_MAP_LEVEL) { return "2b_pZ"; }
  return "3a_pZ";
}
