#include "custom_levels_continue.h"
#include "globals.h"
#include "ns.h"
#include "titlestate.h"

extern ns_struct ns;
extern lid_t next_lid;

static int level_left;

void CustomContinueLeaveLevel() {
  level_left = ns.ldat->lid;
}

void CustomContinueRestartLevel() {
  if (!TitleHasFadedOut()) { return; }
  if (!YesRestartsCustomLevel(level_left, TitleScreenShowing(), title_state)) { return; }
  title_state = TITLE_STATE_MAIN_MENU; /* where the level goes when it ends */
  next_lid = LID_TEST;
}
