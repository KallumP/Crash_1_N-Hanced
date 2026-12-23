#include "playerpair.h"
#include "titlestate.h"

static player_pair TitleScreensPair(int title_screen) {
  if (title_screen == TITLE_STATE_MAIN_MENU) { return MAIN_MENU_PAIR; }
  if (title_screen == TITLE_STATE_GAME_OVER) { return GAME_OVER_PAIR; }
  return NO_PLAYER_PAIR;
}

static player_pair BothPlayersPair(int lid, int title_screen) {
  if (lid == LID_LEVELEND) { return LEVEL_END_PAIR; }
  if (lid == LID_TITLE) { return TitleScreensPair(title_screen); }
  return NO_PLAYER_PAIR;
}

/* the main menu's close-up fits crash's head, not a whole model */
static player_pair LoneModelsPlace(int lid, int title_screen) {
  if (lid == LID_TITLE && title_screen == TITLE_STATE_MAIN_MENU) { return MAIN_MENU_LONE_MODEL; }
  return NO_PLAYER_PAIR;
}

player_pair PlayerPairFor(players_shown players, int lid, int title_screen) {
  switch (players) {
  case BOTH_PLAYERS: return BothPlayersPair(lid, title_screen);
  case LONE_MODEL: return LoneModelsPlace(lid, title_screen);
  default: return NO_PLAYER_PAIR;
  }
}

typedef struct {
  int32_t gap; /* player two's, to player one's left */
  vec shift;   /* of both, from where the game puts crash */
} pair_layout;

static pair_layout LayoutOf(player_pair pair) {
  switch (pair) {
  case MAIN_MENU_PAIR:
    return { MAIN_MENU_PAIR_GAP, { MAIN_MENU_PAIR_RIGHT, -MAIN_MENU_PAIR_DOWN, -MAIN_MENU_PAIR_BACK } };
  case GAME_OVER_PAIR: return { GAME_OVER_PAIR_GAP, { GAME_OVER_PAIR_GAP, 0, 0 } };
  case LEVEL_END_PAIR: return { LEVEL_END_PAIR_GAP, { LEVEL_END_PAIR_GAP / 2, 0, 0 } };
  case MAIN_MENU_LONE_MODEL:
    return { 0, { MAIN_MENU_PAIR_RIGHT - MAIN_MENU_PAIR_GAP / 2, -MAIN_MENU_PAIR_DOWN, -MAIN_MENU_PAIR_BACK } };
  default: return {};
  }
}

int32_t PlayerPairGap(player_pair pair) {
  return LayoutOf(pair).gap;
}

vec PlayerPairShownAt(player_pair pair, vec trans) {
  vec shift;

  shift = LayoutOf(pair).shift;
  trans.x += shift.x;
  trans.y += shift.y;
  trans.z += shift.z;
  return trans;
}

/* the main menu's crash is a close-up of his head, which a model on the floor would be below */
int PlayerPairLiftsModelsToHead(int title_screen) {
  return title_screen == TITLE_STATE_MAIN_MENU;
}
