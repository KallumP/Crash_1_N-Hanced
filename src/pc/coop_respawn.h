#ifndef _PC_COOP_RESPAWN_H_
#define _PC_COOP_RESPAWN_H_

#include "coop.h"

/*
 * co-op respawn (pc): with the last_one_standing setting on, a player whose death would
 * restart the level while the other plays on waits out of play instead, then respawns
 * on the other player. the level restarts once no one plays on
 */
#define COOP_RESPAWN_DELAY_FRAMES 90 /* game frames he waits: 3 seconds */

int CoopRespawnHoldsRestart(int respawn_on, gool_object *dead);
void CoopRespawnWait(coop_respawns *waits, int idx, uint32_t now);
int CoopRespawnWaits(const coop_respawns *waits, int idx);
int CoopRespawnIsDue(const coop_respawns *waits, int idx, uint32_t now);
void CoopRespawnOnPartner(coop_respawns *waits, int idx);
void CoopRespawnsClear(coop_respawns *waits);

#endif /* _PC_COOP_RESPAWN_H_ */
