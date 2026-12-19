#include "hyperspin_game.h"
#include "hyperspin.h"
#include "pad.h"
#include "spin.h"
#include "jumpbits.h"
#include "settings.h"
#include "coop.h"
#include "globals.h"
#include "standin.h"

extern uint32_t frames_elapsed;
extern int paused;
extern ns_struct ns;

typedef struct {
  gool_object *player;
  lid_t lid;
  int respawns;
} hyper_spin_owner;

static hyper_spin hypers[GOOL_PLAYER_COUNT];
static hyper_spin_owner owners[GOOL_PLAYER_COUNT];
static int32_t speeds_this_frame[GOOL_PLAYER_COUNT];
static vec trans_last_frame[GOOL_PLAYER_COUNT];
static int32_t ticks_last_frame[GOOL_PLAYER_COUNT]; /* the ticks his move from trans_last_frame is made over */

typedef struct {
  int32_t x, z, ticks;
} ground_move;

static hyper_spin_owner OwnerNow(gool_object *player) {
  hyper_spin_owner owner = {};
  owner.player = player;
  owner.lid = ns.ldat ? ns.ldat->lid : 0;
  owner.respawns = respawn_count;
  return owner;
}

static int SameOwner(hyper_spin_owner a, hyper_spin_owner b) {
  return a.player == b.player && a.lid == b.lid && a.respawns == b.respawns;
}

/* a new object, level or respawn gives the player's slot a fresh hyper spin */
static hyper_spin *HyperSpinFor(gool_object *player) {
  int idx = CoopPlayerIndex(player);
  hyper_spin_owner now = OwnerNow(player);

  if (!SameOwner(owners[idx], now)) {
    hypers[idx] = {};
    owners[idx] = now;
    trans_last_frame[idx] = player->trans;
    ticks_last_frame[idx] = GoolFrameTicks();
  }
  return &hypers[idx];
}

/* across the ground: how far he rose or fell doesn't count */
static ground_move MovedSinceLastFrame(gool_object *player) {
  int idx = CoopPlayerIndex(player);
  ground_move moved;

  moved.x = player->trans.x - trans_last_frame[idx].x;
  moved.z = player->trans.z - trans_last_frame[idx].z;
  moved.ticks = ticks_last_frame[idx];
  trans_last_frame[idx] = player->trans;
  ticks_last_frame[idx] = GoolFrameTicks();
  return moved;
}

static void FillSpinCharge(gool_object *player) {
  player->memory[SPIN_STAMP_MEMORY] = SpinFullChargeStamp(frames_elapsed);
}

/* entered straight from its end, a spin needs a fresh start frame or it ends at once */
static void ResumeSpin(gool_object *player, uint32_t spin) {
  if (ISERRORCODE(GoolObjectChangeState(player, spin, 0, 0))) { return; }
  player->memory[SPIN_START_MEMORY] = frames_elapsed;
}

/* his movement notes it again if it moves him this frame; a frame it doesn't, he doesn't glow */
static void ForgetSpeed(int idx) {
  speeds_this_frame[idx] = 0;
}

static void NoteSpeed(int idx, int32_t speed) {
  speeds_this_frame[idx] = speed;
}

void HyperSpinPlayerUpdate(gool_object *player) {
  hyper_spin *hyper;
  ground_move moved;

  if (paused) { return; }
  hyper = HyperSpinFor(player);
  ForgetSpeed(CoopPlayerIndex(player));
  moved = MovedSinceLastFrame(player);
  if (!game_settings.hyper_spin || pbak_state || !GoolRunsCrashCode(player)) {
    *hyper = {};
    return;
  }
  HyperSpinSeeMove(hyper, moved.x, moved.z, moved.ticks);
  HyperSpinUpdate(hyper, (CoopPlayerPad(player).tapped & PAD_SQUARE) && HyperSpinHasMomentum(hyper));
  screen_shake = HyperSpinShakeScreen(screen_shake, hyper, frames_elapsed);
  if (HyperSpinIsOn(hyper))
    FillSpinCharge(player);
  if (HyperSpinSpinEnded(hyper, player->state))
    ResumeSpin(player, HyperSpinSpinToResume(hyper->last_state, player->status_a & CRASH_ON_FLOOR));
  HyperSpinSeeState(hyper, player->state);
}

int32_t HyperSpinPlayerSpeed(gool_object *obj, int32_t speed) {
  int idx;

  if (!CoopIsPlayer(obj)) { return speed; }
  idx = CoopPlayerIndex(obj);
  speed = HyperSpinScaleSpeed(&hypers[idx], speed);
  NoteSpeed(idx, speed);
  return speed;
}

static int32_t GlowNow(int idx) {
  return HyperSpinGlow(&hypers[idx], speeds_this_frame[idx]);
}

typedef struct {
  ang rot;
  gool_colors colors;
} look_before_draw;

static look_before_draw looks_before_draw[GOOL_PLAYER_COUNT];

/*
 * a model is turned by rot.x less rot.z, pitched by rot.y, then turned by rot.z: with rot.z at the way he
 * travels (target_rot.x), the pitch leans him that way while his spin turns him. raising rot.y leans forward,
 * and swinging rot.z either side of the way he travels wobbles him left and right
 */
static void LeanForward(gool_object *obj, int32_t tilt) {
  if (tilt == 0) { return; }
  obj->rot.z = obj->target_rot.x + HyperSpinWobble(frames_elapsed);
  obj->rot.y += tilt;
}

void HyperSpinBeforeDraw(gool_object *obj) {
  int idx;

  if (!CoopIsPlayer(obj)) { return; }
  idx = CoopPlayerIndex(obj);
  looks_before_draw[idx].rot = obj->rot;
  looks_before_draw[idx].colors = obj->colors;
  LeanForward(obj, HyperSpinTilt(&hypers[idx]));
  HyperSpinTurnRed(&obj->colors.color_mat, GlowNow(idx));
}

/* the shown model's height in the halo's units, a 256th of world units (his scale comes on when drawn) */
static int HaloRadius(gool_object *obj) {
  return (2 * (StandInShownTopY(obj) - StandInShownMiddleY(obj))) >> 8;
}

/* no turn: the sprite matrix then takes the camera's off it, leaving the halo facing the camera */
static gool_vectors HaloPlace(gool_object *obj) {
  gool_vectors place = obj->vectors;

  place.rot = {};
  place.trans.y += StandInAtScale(StandInShownMiddleY(obj), obj->scale.y);
  return place;
}

static void DrawHalo(gool_object *obj, int32_t glow, void *ot) {
  gool_vectors place;

  if (glow <= 0) { return; }
  place = HaloPlace(obj);
  GoolDrawHaloAt(obj, &place, HaloRadius(obj), HyperSpinHaloColor(glow), ot);
}

void HyperSpinAfterDraw(gool_object *obj, void *ot) {
  int idx;

  if (!CoopIsPlayer(obj)) { return; }
  idx = CoopPlayerIndex(obj);
  obj->rot = looks_before_draw[idx].rot;
  obj->colors = looks_before_draw[idx].colors;
  DrawHalo(obj, GlowNow(idx), ot);
}
