#include <string.h>
#include "coop_respawn.h"

static int PlaysOn(int idx) {
  return CoopPlayerInPlay(idx) && !CoopPlayerIsDying(players[idx]);
}

/* a player other than idx who plays on, or 0 */
static gool_object *Partner(int idx) {
  int other;

  for (other=0;other<GOOL_PLAYER_COUNT;other++) {
    if (other != idx && PlaysOn(other)) { return players[other]; }
  }
  return 0;
}

static int AnotherPlaysOn(int idx) {
  return Partner(idx) != 0;
}

/* dead's script restarts the level at the end of his death; held, he waits out of play */
int CoopRespawnHolds(coop_respawns *waits, int respawn_on, gool_object *dead, uint32_t now) {
  int idx;

  idx = CoopPlayerIndex(dead);
  if (!respawn_on || idx == COOP_NOT_A_PLAYER) { return 0; }
  if (!CoopPlayerIsDying(dead) || !AnotherPlaysOn(idx)) { return 0; }
  waits->waiting[idx] = 1;
  waits->due_at[idx] = now + COOP_RESPAWN_DELAY_FRAMES;
  return 1;
}

int CoopRespawnWaits(const coop_respawns *waits, int idx) {
  return waits->waiting[idx];
}

int CoopRespawnIsDue(const coop_respawns *waits, int idx, uint32_t now) {
  if (!waits->waiting[idx] || !AnotherPlaysOn(idx)) { return 0; }
  return (int32_t)(now - waits->due_at[idx]) >= 0; /* signed, so it holds when the frame count wraps */
}

void CoopRespawnOnPartner(coop_respawns *waits, int idx) {
  gool_object *player, *partner;

  waits->waiting[idx] = 0;
  partner = Partner(idx);
  if (!partner) { return; }
  player = players[idx];
  player->trans = partner->trans;
  player->rot = partner->rot;
  player->target_rot = partner->target_rot;
  player->zone = partner->zone;
}

void CoopRespawnsClear(coop_respawns *waits) {
  memset(waits, 0, sizeof(*waits));
}
