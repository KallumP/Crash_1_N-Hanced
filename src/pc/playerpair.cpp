#include "playerpair.h"
#include "titlestate.h"

static player_pair TitleScreensPair(int title_screen) {
  if (title_screen == TITLE_STATE_MAIN_MENU) { return MAIN_MENU_PAIR; }
  if (title_screen == TITLE_STATE_GAME_OVER) { return GAME_OVER_PAIR; }
  return NO_PLAYER_PAIR;
}

player_pair PlayerPairFor(int two_players, int lid, int title_screen) {
  if (!two_players) { return NO_PLAYER_PAIR; }
  if (lid == LID_LEVELEND) { return LEVEL_END_PAIR; }
  if (lid == LID_TITLE) { return TitleScreensPair(title_screen); }
  return NO_PLAYER_PAIR;
}

int32_t PlayerPairGap(player_pair pair) {
  switch (pair) {
  case MAIN_MENU_PAIR: return MAIN_MENU_PAIR_GAP;
  case GAME_OVER_PAIR: return GAME_OVER_PAIR_GAP;
  case LEVEL_END_PAIR: return LEVEL_END_PAIR_GAP;
  default: return 0;
  }
}

static vec MainMenuShownAt(vec trans) {
  trans.x += MAIN_MENU_PAIR_RIGHT;
  trans.y -= MAIN_MENU_PAIR_DOWN;
  trans.z -= MAIN_MENU_PAIR_BACK;
  return trans;
}

static vec GameOverShownAt(vec trans) {
  trans.x += GAME_OVER_PAIR_GAP;
  return trans;
}

static vec LevelEndShownAt(vec trans) {
  trans.x += LEVEL_END_PAIR_GAP / 2;
  return trans;
}

vec PlayerPairShownAt(player_pair pair, vec trans) {
  switch (pair) {
  case MAIN_MENU_PAIR: return MainMenuShownAt(trans);
  case GAME_OVER_PAIR: return GameOverShownAt(trans);
  case LEVEL_END_PAIR: return LevelEndShownAt(trans);
  default: return trans;
  }
}
