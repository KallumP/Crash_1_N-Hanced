#include "playerlayout.h"
#include "titlestate.h"

static player_layout TitleScreensLayout(int title_screen) {
  if (title_screen == TITLE_STATE_MAIN_MENU) { return MAIN_MENU_PAIR; }
  if (title_screen == TITLE_STATE_GAME_OVER) { return GAME_OVER_PAIR; }
  return NO_PLAYER_LAYOUT;
}

static player_layout BothPlayersLayout(int lid, int title_screen) {
  if (lid == LID_LEVELEND) { return LEVEL_END_PAIR; }
  if (lid == LID_TITLE) { return TitleScreensLayout(title_screen); }
  return NO_PLAYER_LAYOUT;
}

static player_layout LoneModelsLayout(int lid, int title_screen) {
  if (lid == LID_TITLE && title_screen == TITLE_STATE_MAIN_MENU) { return MAIN_MENU_LONE_MODEL; }
  return NO_PLAYER_LAYOUT;
}

player_layout PlayerLayoutFor(players_shown players, int lid, int title_screen) {
  switch (players) {
  case BOTH_PLAYERS: return BothPlayersLayout(lid, title_screen);
  case LONE_MODEL: return LoneModelsLayout(lid, title_screen);
  default: return NO_PLAYER_LAYOUT;
  }
}

typedef struct {
  int32_t gap; /* player two's, to player one's left */
  vec shift;   /* of both, from where the game puts crash */
} layout_offsets;

static layout_offsets LayoutOf(player_layout layout) {
  switch (layout) {
  case MAIN_MENU_PAIR:
    return { MAIN_MENU_PAIR_GAP, { MAIN_MENU_PAIR_RIGHT, -MAIN_MENU_PAIR_DOWN, -MAIN_MENU_PAIR_BACK } };
  case GAME_OVER_PAIR: return { GAME_OVER_PAIR_GAP, { GAME_OVER_PAIR_GAP, 0, 0 } };
  case LEVEL_END_PAIR: return { LEVEL_END_PAIR_GAP, { LEVEL_END_PAIR_GAP / 2, 0, 0 } };
  case MAIN_MENU_LONE_MODEL:
    return { 0, { MAIN_MENU_LONE_MODEL_RIGHT, -MAIN_MENU_PAIR_DOWN, -MAIN_MENU_PAIR_BACK } };
  default: return {};
  }
}

int32_t PlayerLayoutGap(player_layout layout) {
  return LayoutOf(layout).gap;
}

vec PlayerLayoutShownAt(player_layout layout, vec trans) {
  vec shift;

  shift = LayoutOf(layout).shift;
  trans.x += shift.x;
  trans.y += shift.y;
  trans.z += shift.z;
  return trans;
}

/* the main menu frames crash's head, which a model standing on the floor would be below */
int PlayerLayoutLiftsModelsToHead(player_layout layout) {
  return layout == MAIN_MENU_PAIR || layout == MAIN_MENU_LONE_MODEL;
}
