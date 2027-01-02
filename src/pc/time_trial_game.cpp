#include "time_trial_game.h"
#include "time_trial.h"
#include "trial_clock_model.h"
#include "trial_timer_game.h"
#include "trial_tokens.h"
#include "made_model.h"
#include "gfx.h"
#include "globals.h"
#include "ns.h"
#include "pc/levelfloor.h"
#include "pc/gfx/gl.h"
#include "pc/settings.h"
#include "pc/tween.h"

extern ns_struct ns;
extern entry *cur_zone;
extern zone_path *cur_path;
extern int32_t cur_progress;
extern gl_context context;
extern gool_object *crash;

static time_trial_clock placed;
static trial_timer timer;
static int32_t turn, last_turn;
static trial_clock_model clock_model;
static made_model made_clock;
static int clock_is_made;
static gool_object clock_object; /* to draw the model as: it isn't one of the game's objects */

static int ThisLevelGetsClock() {
  time_trial_mode mode;

  mode.setting_on = game_settings.time_trials;
  mode.two_players = game_settings.two_players;
  mode.playing_demo = pbak_state != 0;
  return TimeTrialClockGoesIn(&mode, ns.ldat->lid);
}

void TimeTrialLevelStarts(const gool_object *player) {
  vec way;

  if (!ThisLevelGetsClock()) { return; }
  TrialTimerReset(&timer, ns.ldat->lid);
  way = TimeTrialWayAhead(cur_path->points, cur_path->length, cur_progress >> 8);
  placed.lid = ns.ldat->lid;
  placed.zone = cur_zone->eid;
  placed.spot = TimeTrialClockSpot(placed.lid, &player->trans, &way, LevelFloorAt);
}

static int ClockIsShown() {
  level_ahead_list zones;

  LevelAheadListZonesWithObjects(&zones);
  return TimeTrialClockIsShown(&placed, timer.started, ns.ldat->lid, cur_display_flags, &zones);
}

static void MakeClockOnce() {
  if (clock_is_made) { return; }
  TrialClockMakeModel(&clock_model);
  MadeModelGiveTo(TrialClockFrame(&clock_model), &made_clock, TrialClockHeader(&clock_model), clock_model.polygons);
  clock_is_made = 1;
}

static void DrawClock(int32_t alpha) {
  MakeClockOnce();
  clock_object.trans = placed.spot;
  clock_object.rot.x = TweenLerpAngle(last_turn, turn, alpha);
  clock_object.scale.x = clock_object.scale.y = clock_object.scale.z = 0x1000;
  clock_object.colors = reinterpret_cast<zone_header*>(cur_zone->items[0])->player_colors;
  clock_object.status_b = GOOL_FLAG_KEEPS_COLORS;
  GfxTransformSvtxInOutfit(TrialClockFrame(&clock_model), context.ot, &clock_object, 0);
}

void TimeTrialDraw(int32_t alpha) {
  if (!ThisLevelGetsClock()) { return; }
  if (ClockIsShown()) { DrawClock(alpha); }
  if (TrialTimerIsShown(&timer, ns.ldat->lid, cur_display_flags)) { TrialTimerDraw(&timer); }
}

static int CrashTouchesClock() {
  bound crash_bound, clock_bound;

  if (!crash || !ClockIsShown()) { return 0; }
  GoolObjectCalcBound(crash, &crash_bound);
  clock_bound = TimeTrialClockBound(&placed.spot);
  return TestBoundIntersection(&crash_bound, &clock_bound);
}

void TimeTrialUpdate(int running) {
  last_turn = turn;
  turn = TimeTrialClockTurn(turn, running);
  if (!ThisLevelGetsClock()) { return; }
  TrialTimerStep(&timer, ns.ldat->lid, CrashTouchesClock(), running);
}

static int IsTrialRunning() {
  return ThisLevelGetsClock() && TrialTimerIsOn(&timer, ns.ldat->lid);
}

int TimeTrialHidesEntity(const zone_entity *entity) {
  return TrialTokensHide(IsTrialRunning(), entity->type, entity->subtype);
}

void TimeTrialChangeDrop(int type, int argc, uint32_t *args) {
  if (type != GOOL_PICKUP_TYPE || argc == 0) { return; }
  args[0] = TrialTokensBoxDrop(IsTrialRunning(), args[0]);
}
