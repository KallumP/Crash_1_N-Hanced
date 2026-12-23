#include "levelendpair.h"

map_trail_spot LevelEndPairSpotBeside(vec trans, ang rot) {
  return MapFollowerSpotBeside(trans, rot, LEVEL_END_PAIR_GAP);
}

vec LevelEndPairShownAt(vec trans) {
  trans.x += LEVEL_END_PAIR_GAP / 2;
  return trans;
}
