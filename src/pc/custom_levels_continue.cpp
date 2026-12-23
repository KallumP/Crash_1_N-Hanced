#include "custom_levels_continue.h"
#include "common.h"
#include "titlestate.h"

static int PickedYes(int title_screen, int next_title_screen) {
  return title_screen == TITLE_STATE_GAME_OVER && next_title_screen == TITLE_STATE_MAP;
}

int YesRestartsCustomLevel(int level_left, int title_screen, int next_title_screen) {
  return level_left == LID_TEST && PickedYes(title_screen, next_title_screen);
}
