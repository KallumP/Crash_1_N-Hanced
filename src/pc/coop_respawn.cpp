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

/* dead's script restarts the level once his death is over: not while another plays on */
int CoopRespawnHoldsRestart(int respawn_on, gool_object *dead) {
  int idx;

  idx = CoopPlayerIndex(dead);
  if (!respawn_on || idx == COOP_NOT_A_PLAYER) { return 0; }
  return CoopPlayerIsDying(dead) && AnotherPlaysOn(idx);
}

void CoopRespawnWait(coop_respawns *waits, int idx, uint32_t now) {
  waits->waiting[idx] = 1;
  waits->due_at[idx] = now + COOP_RESPAWN_DELAY_FRAMES;
}

int CoopRespawnWaits(const coop_respawns *waits, int idx) {
  return waits->waiting[idx] && CoopPlayerInLevel(idx);
}

int CoopRespawnIsDue(const coop_respawns *waits, int idx, uint32_t now) {
  if (!waits->waiting[idx] || !AnotherPlaysOn(idx)) { return 0; }
  return (int32_t)(now - waits->due_at[idx]) >= 0; /* signed, so it holds when the frame count wraps */
}

/* running: the game isn't paused. a pause doesn't count towards the wait */
coop_respawn_step CoopRespawnStep(const coop_respawns *waits, int idx, uint32_t now, int running) {
  if (!CoopRespawnWaits(waits, idx)) { return COOP_RESPAWN_PLAYS; }
  if (running && CoopRespawnIsDue(waits, idx, now)) { return COOP_RESPAWN_RESPAWNS; }
  return COOP_RESPAWN_WAITS;
}

void CoopRespawnOnPartner(coop_respawns *waits, int idx) {
  gool_object *player, *partner;

  partner = Partner(idx);
  if (!partner) { return; }
  player = players[idx];
  player->trans = partner->trans;
  player->rot = partner->rot;
  player->target_rot = partner->target_rot;
  player->scale = partner->scale;
  player->zone = partner->zone;
  waits->waiting[idx] = 0;
}

void CoopRespawnsClear(coop_respawns *waits) {
  memset(waits, 0, sizeof(*waits));
}
