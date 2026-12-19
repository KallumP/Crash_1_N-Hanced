#include "hyperspin_game.h"
#include "hyperspin.h"
#include "pad.h"
#include "spin.h"
#include "jumpbits.h"
#include "settings.h"
#include "coop.h"
#include "globals.h"
#include "gfx.h"
#include "standin.h"
#include "gfx/soft.h"
#include "gfx/gl.h"

extern uint32_t frames_elapsed;
extern int paused;
extern ns_struct ns;
extern sw_transform_struct params;
extern uint32_t screen_proj;
extern mat16 ms_rot;

typedef struct {
  gool_object *player;
  lid_t lid;
  int respawns;
} hyper_spin_owner;

static hyper_spin hypers[GOOL_PLAYER_COUNT];
static hyper_spin_owner owners[GOOL_PLAYER_COUNT];
static int32_t speeds[GOOL_PLAYER_COUNT]; /* each player's, as HyperSpinPlayerSpeed gave it this frame */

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
  }
  return &hypers[idx];
}

static void FillSpinCharge(gool_object *player) {
  player->memory[SPIN_STAMP_MEMORY] = SpinFullChargeStamp(frames_elapsed);
}

/* entered straight from its end, a spin needs a fresh start frame or it ends at once */
static void ResumeSpin(gool_object *player, uint32_t spin) {
  if (ISERRORCODE(GoolObjectChangeState(player, spin, 0, 0))) { return; }
  player->memory[SPIN_START_MEMORY] = frames_elapsed;
}

void HyperSpinPlayerUpdate(gool_object *player) {
  hyper_spin *hyper;

  if (paused) { return; }
  hyper = HyperSpinFor(player);
  speeds[CoopPlayerIndex(player)] = 0;
  if (!game_settings.hyper_spin || pbak_state || !GoolRunsCrashCode(player)) {
    *hyper = {};
    return;
  }
  HyperSpinUpdate(hyper, (CoopPlayerPad(player).tapped & PAD_SQUARE) != 0);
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
  speeds[idx] = HyperSpinScaleSpeed(&hypers[idx], speed);
  return speeds[idx];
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
  hyper_spin *hyper;
  int idx;

  if (!CoopIsPlayer(obj)) { return; }
  idx = CoopPlayerIndex(obj);
  hyper = &hypers[idx];
  looks_before_draw[idx].rot = obj->rot;
  looks_before_draw[idx].colors = obj->colors;
  LeanForward(obj, HyperSpinTilt(hyper));
  HyperSpinTurnRed(&obj->colors.color_mat, HyperSpinGlow(hyper, speeds[idx]));
}

void HyperSpinAfterDraw(gool_object *obj) {
  int idx;

  if (!CoopIsPlayer(obj)) { return; }
  idx = CoopPlayerIndex(obj);
  obj->rot = looks_before_draw[idx].rot;
  obj->colors = looks_before_draw[idx].colors;
}

#define HALO_RADIUS (STANDIN_CRASH_HEIGHT_Y >> 8) /* his height, in the halo's units: it spans twice that */
#define HALO_DEPTH  0x3C00

/* his position with no turn, so the halo faces the camera, raised to the middle of his body */
static gool_vectors HaloPlace(gool_object *obj) {
  gool_vectors place = obj->vectors;

  place.rot.x = place.rot.y = place.rot.z = 0;
  place.trans.y += STANDIN_CRASH_HEIGHT_Y / 2;
  return place;
}

void HyperSpinDrawHalo(gool_object *obj, void *ot) {
  gool_vectors place;
  rgb8 color;
  int idx;

  if (!CoopIsPlayer(obj)) { return; }
  idx = CoopPlayerIndex(obj);
  color = HyperSpinHaloColor(HyperSpinGlow(&hypers[idx], speeds[idx]));
  if (color.r + color.g + color.b == 0) { return; }
  place = HaloPlace(obj);
  if (!SwCalcSpriteRotMatrix(&place, reinterpret_cast<gool_vectors*>(&cam_trans_prev), 0, 0, &ms_rot,
    screen_proj, HALO_DEPTH, &params)) { return; }
  SwTransformHalo(ot, HALO_RADIUS, color, GoolSpriteFar(obj), GLGetPrimsTail(), &params);
}
