#ifndef _PC_GEMLESS_SAVING_H_
#define _PC_GEMLESS_SAVING_H_

#include "common.h"
#include "gool.h"
#include "pc/levelend.h"

extern uint32_t GemlessSavingLevelEndState(int gemless_saving, int *start_at_save_screen,
  gool_object *obj, uint32_t state);

extern int ShouldOpenLevelEndScreen(int gemless_saving, int already_redirected,
  gool_object *obj, uint32_t requested_lid, uint32_t current_game_state);

extern int ShouldKeepMapProgress(int gemless_saving, gool_object *obj, uint32_t state);

extern int IsGemlessSavingOn(int memory_card, int gemless_saving, int playing_demo,
  uint32_t played_lid);
extern uint32_t LevelPlayed(uint32_t lid, uint32_t ended_level);

#endif /* _PC_GEMLESS_SAVING_H_ */
