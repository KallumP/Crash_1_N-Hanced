#ifndef _PC_EASYMODE_H_
#define _PC_EASYMODE_H_

#include <stdint.h>
#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * easy mode (pc): a death doesn't cost the box gem. the original game takes it
 * three ways, and easy mode undoes each:
 * - a respawn clears every box's broken and filled-in flags, so a switch hit
 *   before the checkpoint leaves its boxes as outlines
 * - it sets the box count to 0, so the boxes broken before the checkpoint never
 *   count again
 * - at the end pad, WillC gives the gem only if death_count is 0
 */
#define EASY_MODE_GEM_EXEC_EID       0x7492aacd /* WillC */
#define EASY_MODE_BROKEN_BIT         0x2        /* a spawn's flag: a box broken */
#define EASY_MODE_FILL_BIT           0x4        /* a spawn's flag: a switch hit, or a box it filled in */
#define EASY_MODE_HIT_BIT            0x8        /* a spawn's flag: a checkpoint hit */
#define EASY_MODE_CHECKPOINT_SUBTYPE 4
#define EASY_MODE_LID_COUNT          64
#define EASY_MODE_SPAWN_COUNT        304        /* GOOL_SPAWN_COUNT */

enum { EASY_MODE_NOT_A_BOX, EASY_MODE_BOX, EASY_MODE_CHECKPOINT };

/* each level's spawn ids, noted as the game spawns them */
typedef struct {
  uint8_t kind[EASY_MODE_LID_COUNT][EASY_MODE_SPAWN_COUNT];
} easy_mode_boxes;

/* the boxes counted since the respawn point */
typedef struct {
  uint32_t lid;
  uint8_t counted[EASY_MODE_SPAWN_COUNT];
} easy_mode_counts;

extern uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths);
extern void EasyModeSeeEntity(easy_mode_boxes *boxes, uint32_t lid, uint32_t id, uint32_t type,
  uint32_t subtype);
extern void EasyModeKeepBoxes(int easy, const easy_mode_boxes *boxes, uint32_t lid,
  uint32_t *spawns, const uint32_t *saved_spawns);
extern void EasyModeForgetCounts(easy_mode_counts *counts, uint32_t lid);
extern void EasyModeRestartCounts(easy_mode_counts *counts, const easy_mode_boxes *boxes, uint32_t lid,
  const uint32_t *saved_spawns);
extern int EasyModeCountOnce(int easy, easy_mode_counts *counts, const easy_mode_boxes *boxes, uint32_t lid,
  uint32_t id);

#ifdef __cplusplus
}
#endif

#endif /* _PC_EASYMODE_H_ */
