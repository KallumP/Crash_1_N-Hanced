#ifndef _PC_COOP_RESPAWN_H_
#define _PC_COOP_RESPAWN_H_

#include "common.h"
#include "gool.h"

/*
 * co-op respawn (pc): with the last_one_standing setting on, a player whose death would
 * restart the level while the other plays on waits out of play instead, then comes
 * back on the other player. the level restarts once no one plays on
 */
#define COOP_RESPAWN_DELAY_FRAMES 90 /* game frames he waits: 3 seconds */

int CoopRespawnHolds(int respawn_on, gool_object *dead, uint32_t now);
int CoopRespawnWaits(int idx);
int CoopRespawnIsDue(int idx, uint32_t now);
void CoopRespawnOnPartner(int idx);
void CoopRespawnsClear(void);

#endif /* _PC_COOP_RESPAWN_H_ */
