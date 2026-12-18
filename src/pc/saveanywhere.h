#ifndef _PC_SAVEANYWHERE_H_
#define _PC_SAVEANYWHERE_H_

#include "common.h"
#include "gool.h"

/*
 * the level end screen (exec GamOC, subtype 9) starts in 14. with a gem it goes
 * 16 -> 17 -> 18, which waits for a button, -> 20, which opens the save screen
 * and then goes to the map. without a gem, 15 (the box tally) goes to 19, the
 * map. finishing a level after a death or a boss skips the level end screen:
 * crash (WillC) goes straight to the map
 */
#define SAVE_ANYWHERE_CRASH_EID    0x7492aacd /* WillC */
#define LEVEL_END_EXEC_EID         0x5452d94d /* GamOC */
#define LEVEL_END_SCREEN_SUBTYPE   9
#define LEVEL_END_START_STATE      14
#define LEVEL_END_BOX_TALLY_STATE  15
#define LEVEL_END_CONTINUE_STATE   18
#define LEVEL_END_TO_MAP_STATE     19
#define LEVEL_END_SAVE_SCREEN_STATE 20

extern uint32_t SaveAnywhereNextState(int save_anywhere, int *start_at_save,
  gool_object *obj, uint32_t state);

extern int ShouldOpenLevelEndScreen(int save_anywhere, int already_redirected, gool_object *obj,
  uint32_t next_lid, uint32_t current_game_state);

extern int ShouldSaveLevelProgress(int save_anywhere, gool_object *obj, uint32_t state);

#endif /* _PC_SAVEANYWHERE_H_ */
