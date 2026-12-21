#ifndef _PC_COOP_RESPAWN_H_
#define _PC_COOP_RESPAWN_H_

#include "coop.h"

/*
 * co-op respawn (pc): with the last_one_standing setting on, a player whose death would
 * restart the level while the other plays on waits out of play instead, then respawns
 * on the other player. the level restarts once no one plays on
 */
#define COOP_RESPAWN_DELAY_FRAMES 90 /* game frames he waits: 3 seconds */
#define COOP_GHOST_LIFT 0x20000 /* how far above his partner a waiting player floats: a little over a box */
#define COOP_GHOST_EASE 8       /* he closes 1/8 of the gap to there a frame */

typedef enum {
  COOP_RESPAWN_PLAYS,    /* he isn't waiting */
  COOP_RESPAWN_WAITS,    /* his code doesn't run this frame */
  COOP_RESPAWN_RESPAWNS, /* he goes onto his partner and plays from this frame */
} coop_respawn_step;

int CoopRespawnHoldsRestart(int respawn_on, gool_object *dead);
void CoopRespawnWait(coop_respawns *waits, int idx, uint32_t now);
int CoopRespawnWaits(const coop_respawns *waits, int idx);
int CoopRespawnIsDue(const coop_respawns *waits, int idx, uint32_t now);
coop_respawn_step CoopRespawnStep(const coop_respawns *waits, int idx, uint32_t now, int running);
void CoopRespawnOnPartner(coop_respawns *waits, int idx);
int CoopRespawnFramesWaited(const coop_respawns *waits, int idx, uint32_t now);
void CoopRespawnFollowPartner(int idx);
void CoopRespawnRuns(coop_respawns *waits, int idx, uint32_t now);
int CoopGhostOpacity(const coop_respawns *waits, int idx);

#endif /* _PC_COOP_RESPAWN_H_ */
