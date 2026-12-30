#include "coop_respawn.h"
#include "ghost.h"

static int PlaysOn(int idx) {
  return CoopPlayerInPlay(idx) && !CoopPlayerIsDying(players[idx]);
}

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
  waits->last_run[idx] = now;
}

int CoopRespawnWaits(const coop_respawns *waits, int idx) {
  return waits->waiting[idx] && CoopPlayerInLevel(idx);
}

static int32_t FramesUntilDue(const coop_respawns *waits, int idx, uint32_t now) {
  return (int32_t)(waits->due_at[idx] - now); /* signed, so it holds when the frame count wraps */
}

int CoopRespawnIsDue(const coop_respawns *waits, int idx, uint32_t now) {
  if (!waits->waiting[idx] || !AnotherPlaysOn(idx)) { return 0; }
  return FramesUntilDue(waits, idx, now) <= 0;
}

int CoopRespawnFramesWaited(const coop_respawns *waits, int idx, uint32_t now) {
  return COOP_RESPAWN_DELAY_FRAMES - max(FramesUntilDue(waits, idx, now), 0);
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

static int32_t EaseTowards(int32_t from, int32_t to) {
  return from + (to - from) / COOP_GHOST_EASE;
}

/* a death on a bonus round leaves him with none, and nothing to draw */
static void AnimateAs(gool_object *ghost, const gool_object *partner) {
  if (ghost->anim_seq) { return; }
  ghost->anim_seq = partner->anim_seq;
  ghost->anim_frame = partner->anim_frame;
}

void CoopRespawnFollowPartner(int idx) {
  gool_object *ghost, *partner;

  partner = Partner(idx);
  if (!partner) { return; }
  ghost = players[idx];
  ghost->trans.x = EaseTowards(ghost->trans.x, partner->trans.x);
  ghost->trans.y = EaseTowards(ghost->trans.y, partner->trans.y + COOP_GHOST_LIFT);
  ghost->trans.z = EaseTowards(ghost->trans.z, partner->trans.z);
  ghost->rot = partner->rot;
  ghost->target_rot = partner->target_rot;
  ghost->scale = partner->scale;
  ghost->zone = partner->zone;
  AnimateAs(ghost, partner);
}

void CoopRespawnRuns(coop_respawns *waits, int idx, uint32_t now) {
  waits->last_run[idx] = now;
}

/* frames_elapsed runs on through a pause, which the wait doesn't count */
int CoopGhostOpacity(const coop_respawns *waits, int idx) {
  return GhostOpacity(CoopRespawnFramesWaited(waits, idx, waits->last_run[idx]));
}
