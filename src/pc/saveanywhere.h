#ifndef _PC_SAVEANYWHERE_H_
#define _PC_SAVEANYWHERE_H_

#include "common.h"
#include "gool.h"

/*
 * save anywhere (pc): the level end screen offers the save screen after any
 * level, not just one with a gem. the screen (exec GamOC, subtype 9) counts the
 * boxes, then a gem goes 16 -> 17 -> 18, the save screen, and no gem goes
 * 15 -> 19, the map. with save anywhere on, 15 goes to 18 instead.
 * a boss level skips the level end screen: crash (WillC) goes straight to the
 * map. with save anywhere on, he goes to the level end screen instead, where
 * the screen goes from its start (14) straight to 18, with no boxes to count
 */
#define SAVE_ANYWHERE_CRASH_EID    0x7492aacd /* WillC */
#define LEVEL_END_EXEC_EID         0x5452d94d /* GamOC */
#define LEVEL_END_SCREEN_SUBTYPE   9
#define LEVEL_END_START_STATE      14
#define LEVEL_END_BOX_TALLY_STATE  15
#define LEVEL_END_SAVE_STATE       18
#define LEVEL_END_TO_MAP_STATE     19

extern uint32_t SaveAnywhereNextState(int save_anywhere, uint32_t ended_level,
  gool_object *obj, uint32_t state);
extern int SaveAnywhereSendsBossToLevelEnd(int save_anywhere, gool_object *obj,
  uint32_t lid, uint32_t next_lid);

extern int ShouldOpenLevelEndScreen(int save_anywhere, gool_object *obj,
  uint32_t next_lid, uint32_t current_game_state);

#endif /* _PC_SAVEANYWHERE_H_ */
