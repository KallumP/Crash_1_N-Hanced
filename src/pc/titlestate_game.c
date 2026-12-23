/*
 * the title level's screens, in the game (pc). see titlestate.h
 */
#include "titlestate.h"
#include "common.h"
#include "ns.h"
#include "title.h"

#define TRANSITION_FADED_OUT 7

extern ns_struct ns;
extern title_struct *title;

/* not title_state: that changes when the next screen is asked for, before this one fades out */
int TitleScreenShowing() {
  if (!ns.ldat || ns.ldat->lid != LID_TITLE || !title) { return NO_TITLE_SCREEN; }
  return title->state;
}

int TitleHasFadedOut() {
  if (TitleScreenShowing() == NO_TITLE_SCREEN) { return 0; }
  return title->transition_state == TRANSITION_FADED_OUT;
}

int TitleMapIsUp() {
  return TitleScreenShowing() == TITLE_STATE_MAP;
}
