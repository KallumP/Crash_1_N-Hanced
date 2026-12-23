#include "titlepair.h"

map_trail_spot TitlePairSpotBeside(vec trans, ang rot) {
  return MapFollowerSpotBeside(trans, rot, TITLE_PAIR_GAP);
}

vec TitlePairShownAt(vec trans) {
  trans.x += TITLE_PAIR_RIGHT;
  trans.y -= TITLE_PAIR_DOWN;
  trans.z -= TITLE_PAIR_BACK;
  return trans;
}
