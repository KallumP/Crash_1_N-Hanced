#include <string.h>
#include "coop_respawn.h"
#include "coop.h"

static int waiting[GOOL_PLAYER_COUNT];
static uint32_t back_at[GOOL_PLAYER_COUNT]; /* the frames_elapsed each can come back at */

static int PlaysOn(int idx) {
  return CoopPlayerInPlay(idx) && !CoopPlayerIsDying(players[idx]);
}

static int AnotherPlaysOn(int idx) {
  int other;

  for (other=0;other<GOOL_PLAYER_COUNT;other++) {
    if (other != idx && PlaysOn(other)) { return 1; }
  }
  return 0;
}

/* dead's script restarts the level at the end of his death; held, he waits out of play */
int CoopRespawnHolds(int respawn_on, gool_object *dead, uint32_t now) {
  int idx;

  idx = CoopPlayerIndex(dead);
  if (!respawn_on || idx == COOP_NOT_A_PLAYER) { return 0; }
  if (!CoopPlayerIsDying(dead) || !AnotherPlaysOn(idx)) { return 0; }
  waiting[idx] = 1;
  back_at[idx] = now + COOP_RESPAWN_DELAY_FRAMES;
  return 1;
}

int CoopRespawnWaits(int idx) {
  return waiting[idx];
}

int CoopRespawnIsDue(int idx, uint32_t now) {
  if (!waiting[idx] || !AnotherPlaysOn(idx)) { return 0; }
  return (int32_t)(now - back_at[idx]) >= 0; /* signed, so it holds when the frame count wraps */
}

void CoopRespawnOnPartner(int idx) {
}

void CoopRespawnsClear(void) {
  memset(waiting, 0, sizeof(waiting));
}
