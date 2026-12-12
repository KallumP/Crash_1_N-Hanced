#include "titlepair.h"

map_trail_spot TitlePairSpotBeside(vec trans, ang rot) {
  map_trail_spot spot;

  spot.trans = trans;
  spot.trans.x -= TITLE_PAIR_GAP;
  spot.rot = rot;
  return spot;
}

vec TitlePairShownAt(vec trans) {
  trans.x += TITLE_PAIR_RIGHT;
  trans.y -= TITLE_PAIR_DOWN;
  trans.z -= TITLE_PAIR_BACK;
  return trans;
}
