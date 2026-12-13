#ifndef _PC_EASYMODE_H_
#define _PC_EASYMODE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * easy mode (pc): a death doesn't cost the box gem. the game takes it three ways,
 * and easy mode undoes each: a respawn clears every box's broken and filled-in
 * bits, so a switch hit before the checkpoint leaves its boxes as outlines; it
 * sets the box count to 0, so the boxes broken before the checkpoint never count
 * again; and at the end pad, WillC gives the gem only if death_count is 0. in easy
 * mode a respawn puts each box back as the respawn point saved it, with its count.
 * after a respawn the checkpoint counts itself each time it respawns, so in easy
 * mode a box adds to the count only once
 */
#define EASY_MODE_GEM_EXEC_EID 0x7492aacd /* WillC: decides at the end pad whether the box gem appears */
#define EASY_MODE_BOX_TYPE     0x22       /* a box entity's type, switches, outlines and checkpoints too */
#define EASY_MODE_BROKEN_BIT   2          /* a spawn's bit 2: a box that's broken */
#define EASY_MODE_FILL_BIT     4          /* a spawn's bit 3: a switch that's hit, or a box it filled in */
#define EASY_MODE_HIT_BIT      8          /* a spawn's bit 4: a checkpoint that's hit */
#define EASY_MODE_CHECKPOINT_SUBTYPE 4    /* a box's subtype as a checkpoint */

/* what easy mode notes of each spawn id */
enum { EASY_MODE_NOT_A_BOX, EASY_MODE_BOX, EASY_MODE_CHECKPOINT };
#define EASY_MODE_LID_COUNT    64         /* level ids noted, from 0 */
#define EASY_MODE_SPAWN_COUNT  304        /* a level's spawn ids, from 0: GOOL_SPAWN_COUNT */

/* which of each level's spawn ids are boxes, and which checkpoints, noted as the game spawns them */
typedef struct {
  uint8_t kind[EASY_MODE_LID_COUNT][EASY_MODE_SPAWN_COUNT];
} easy_mode_boxes;

extern easy_mode_boxes easy_boxes;

/* the boxes of level lid counted since its respawn point */
typedef struct {
  uint32_t lid;
  uint8_t counted[EASY_MODE_SPAWN_COUNT];
} easy_mode_counts;

extern easy_mode_counts easy_counts;

/* the deaths reader sees as it reads death_count: none for the gem's check in easy mode */
extern uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths);

/* note whether level lid's spawn id is a box, or a checkpoint, by its entity's type and subtype */
extern void EasyModeSeeEntity(easy_mode_boxes *boxes, uint32_t lid, uint32_t id, uint32_t type,
  uint32_t subtype);

/* in easy mode, each box a respawn cleared is as the respawn point saved it: broken, or filled in */
extern void EasyModeKeepBoxes(int easy, const easy_mode_boxes *boxes, uint32_t lid,
  uint32_t *spawns, const uint32_t *saved_spawns, int count);

/* the boxes broken as crash respawns: in easy mode, the respawn point's */
extern int EasyModeRespawnBoxes(int easy, int boxes, int saved_boxes);

/* forget the boxes counted, as level lid loads */
extern void EasyModeForgetCounts(easy_mode_counts *counts, uint32_t lid);

/* note the boxes the respawn point had counted: the boxes broken, and the checkpoints hit */
extern void EasyModeCountFrom(easy_mode_counts *counts, const easy_mode_boxes *boxes, uint32_t lid,
  const uint32_t *saved_spawns, int count);

/* whether spawn id adds to the count as it breaks: in easy mode, a box only once */
extern int EasyModeCounts(int easy, easy_mode_counts *counts, const easy_mode_boxes *boxes, uint32_t lid,
  uint32_t id);

#ifdef __cplusplus
}
#endif

#endif /* _PC_EASYMODE_H_ */
