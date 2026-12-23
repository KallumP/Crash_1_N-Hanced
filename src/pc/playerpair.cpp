#include "playerpair.h"

player_pair PlayerPairFor(int two_players, int main_menu_is_up, int lid) {
  if (!two_players) { return NO_PLAYER_PAIR; }
  if (main_menu_is_up) { return MAIN_MENU_PAIR; }
  if (lid == LID_LEVELEND) { return LEVEL_END_PAIR; }
  return NO_PLAYER_PAIR;
}

int32_t PlayerPairGap(player_pair pair) {
  switch (pair) {
  case MAIN_MENU_PAIR: return TITLE_PAIR_GAP;
  case LEVEL_END_PAIR: return LEVEL_END_PAIR_GAP;
  default: return 0;
  }
}

static vec MainMenuShownAt(vec trans) {
  trans.x += TITLE_PAIR_RIGHT;
  trans.y -= TITLE_PAIR_DOWN;
  trans.z -= TITLE_PAIR_BACK;
  return trans;
}

static vec LevelEndShownAt(vec trans) {
  trans.x += LEVEL_END_PAIR_GAP / 2;
  return trans;
}

vec PlayerPairShownAt(player_pair pair, vec trans) {
  switch (pair) {
  case MAIN_MENU_PAIR: return MainMenuShownAt(trans);
  case LEVEL_END_PAIR: return LevelEndShownAt(trans);
  default: return trans;
  }
}
