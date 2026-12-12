/*
 * the title level's screens, in the game (pc). see titlestate.h
 */
#include "titlestate.h"
#include "common.h"
#include "ns.h"
#include "title.h"

extern ns_struct ns;
extern title_struct *title;

/* the screen showing: title_state changes as soon as a screen asks for the next, before it fades out */
static int TitleScreenIsUp(int state) {
  return ns.ldat && ns.ldat->lid == LID_TITLE && title && title->state == state;
}

int TitleMapIsUp() {
  return TitleScreenIsUp(TITLE_STATE_MAP);
}

int TitleMainMenuIsUp() {
  return TitleScreenIsUp(TITLE_STATE_MAIN_MENU);
}
