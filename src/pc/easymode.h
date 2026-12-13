#ifndef _PC_EASYMODE_H_
#define _PC_EASYMODE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * easy mode (pc): a death doesn't cost the box gem. the game takes it three ways,
 * and easy mode undoes each: a respawn sets the box count to 0, so the boxes broken
 * before the checkpoint never count again; it clears every switch's fill, so a
 * switch hit before the checkpoint stays gone while its boxes go back to outlines;
 * and at the end pad, WillC gives the gem only if death_count is 0
 */
#define EASY_MODE_GEM_EXEC_EID 0x7492aacd /* WillC: decides at the end pad whether the box gem appears */
#define EASY_MODE_FILL_BIT     4          /* a spawn's bit 3: a switch that's hit, or a box it filled in */

/* the deaths reader sees as it reads death_count: none for the gem's check in easy mode */
extern uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths);

/* the boxes broken as crash respawns: in easy mode, the count the checkpoint kept */
extern int EasyModeRespawnBoxes(int easy, int boxes, int checkpoint_boxes);

/* in easy mode, a switch hit or a box filled in by the checkpoint stays so after a respawn */
extern void EasyModeKeepFills(int easy, uint32_t *spawns, const uint32_t *checkpoint_spawns, int count);

#ifdef __cplusplus
}
#endif

#endif /* _PC_EASYMODE_H_ */
