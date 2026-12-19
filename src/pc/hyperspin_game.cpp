#include "hyperspin_game.h"
#include "hyperspin.h"
#include "pad.h"
#include "spin.h"
#include "settings.h"
#include "coop.h"
#include "globals.h"

extern uint32_t frames_elapsed;

static hyper_spin hypers[GOOL_PLAYER_COUNT];

static int RunsCrashCode(gool_object *player) {
  return player->global->eid == GOOL_CRASH_EXEC_EID;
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

  hyper = &hypers[CoopPlayerIndex(player)];
  if (!game_settings.hyper_spin || pbak_state) {
    *hyper = {};
    return;
  }
  HyperSpinUpdate(hyper, (CoopPlayerPad(player).tapped & PAD_SQUARE) != 0);
  if (!RunsCrashCode(player)) { return; }
  if (HyperSpinIsOn(hyper))
    FillSpinCharge(player);
  if (HyperSpinSpinEnded(hyper, player->state))
    ResumeSpin(player, hyper->last_state);
  HyperSpinSeeState(hyper, player->state);
}

int32_t HyperSpinPlayerSpeed(gool_object *obj, int32_t speed) {
  if (!CoopIsPlayer(obj)) { return speed; }
  return (int32_t)(((int64_t)speed * HyperSpinSpeedScale(&hypers[CoopPlayerIndex(obj)])) / HYPER_SPIN_SPEED_NORMAL);
}
