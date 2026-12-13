#ifndef _PC_EASYMODE_H_
#define _PC_EASYMODE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * easy mode (pc): a death doesn't cost the box gem. the game takes it three ways,
 * and easy mode undoes each: a respawn clears every box's broken and filled-in
 * bits, so the boxes broken since the checkpoint come back and the switches hit
 * before it leave their boxes as outlines; it sets the box count to 0, so the
 * boxes broken before the checkpoint never count again; and at the end pad,
 * WillC gives the gem only if death_count is 0
 */
#define EASY_MODE_GEM_EXEC_EID 0x7492aacd /* WillC: decides at the end pad whether the box gem appears */
#define EASY_MODE_BOX_TYPE     0x22       /* a box entity's type, switches, outlines and checkpoints too */
#define EASY_MODE_BROKEN_BIT   2          /* a spawn's bit 2: a box that's broken */
#define EASY_MODE_FILL_BIT     4          /* a spawn's bit 3: a switch that's hit, or a box it filled in */
#define EASY_MODE_LID_COUNT    64         /* level ids noted, from 0 */
#define EASY_MODE_SPAWN_COUNT  304        /* a level's spawn ids, from 0: GOOL_SPAWN_COUNT */
#define EASY_MODE_NO_CHECKPOINT -1

/* which of each level's spawn ids are boxes, noted as the game spawns them */
typedef struct {
  uint8_t is_box[EASY_MODE_LID_COUNT][EASY_MODE_SPAWN_COUNT];
} easy_mode_boxes;

extern easy_mode_boxes easy_boxes;

/* the deaths reader sees as it reads death_count: none for the gem's check in easy mode */
extern uint32_t EasyModeDeathsRead(int easy, uint32_t reader_eid, uint32_t deaths);

/* note whether level lid's spawn id is a box, by its entity's type */
extern void EasyModeSeeEntity(easy_mode_boxes *boxes, uint32_t lid, uint32_t id, uint32_t type);

/* in easy mode, each box a respawn cleared is as it was at the death: broken, or filled in.
   the checkpoint (a spawn id, or EASY_MODE_NO_CHECKPOINT) comes back, to count itself again */
extern void EasyModeKeepBoxes(int easy, const easy_mode_boxes *boxes, uint32_t lid, int checkpoint,
  uint32_t *spawns, const uint32_t *spawns_at_death, int count);

/* the boxes broken as crash respawns: in easy mode, the death's, less the checkpoint that counts itself again */
extern int EasyModeRespawnBoxes(int easy, int boxes, int boxes_at_death, int has_checkpoint);

#ifdef __cplusplus
}
#endif

#endif /* _PC_EASYMODE_H_ */
