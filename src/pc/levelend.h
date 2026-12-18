#ifndef _PC_LEVELEND_H_
#define _PC_LEVELEND_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the level end screen object's exec slot; it looks up the box total of the
   level that ended by its id (from a list of the game's own levels) and keeps
   it in memory[6] */
#define LEVELEND_EXEC_GAMOC  52
#define LEVELEND_BOX_TOTAL   6

/*
 * the level end screen (GamOC, subtype 9) starts in 14. with a gem it goes 16 -> 17 -> 18, which
 * waits for a button, -> 20, which opens the save screen and then goes to the map. without a gem,
 * 15 (the box tally) goes to 19, the map
 */
#define LEVELEND_EXEC_EID         0x5452d94d
#define LEVELEND_SCREEN_SUBTYPE   9
#define LEVELEND_START_STATE      14
#define LEVELEND_BOX_TALLY_STATE  15
#define LEVELEND_CONTINUE_STATE   18
#define LEVELEND_TO_MAP_STATE     19
#define LEVELEND_SAVE_SCREEN_STATE 20

extern int LevelEndBoxTotal(int exec, uint32_t lid, uint32_t *total);

#ifdef __cplusplus
}
#endif

#endif /* _PC_LEVELEND_H_ */
