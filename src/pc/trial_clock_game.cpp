#include "trial_clock_game.h"
#include "time_trial.h"
#include "trial_clock_model.h"
#include "made_model.h"
#include "gfx.h"
#include "globals.h"
#include "ns.h"
#include "pc/levelfloor.h"
#include "pc/gfx/gl.h"
#include "pc/settings.h"
#include "pc/tween.h"

#define CLOCK_TURN_A_FRAME 64 /* in 12 bit angles: round in about 2 seconds */

extern ns_struct ns;
extern entry *cur_zone;
extern zone_path *cur_path;
extern int32_t cur_progress;
extern gl_context context;

static time_trial_clock placed;
static int32_t turn, last_turn;
static trial_clock_model clock_model;
static made_model made_clock;
static int clock_is_made;
static gool_object clock_object; /* what the model is drawn as: it isn't one of the game's objects, and runs no code */

static int LevelHasClock() {
  time_trial_mode mode;

  mode.setting_on = game_settings.time_trials;
  mode.two_players = game_settings.two_players;
  mode.playing_demo = pbak_state != 0;
  return TimeTrialHasClock(&mode, ns.ldat->lid);
}

/* when crash starts a level */
void TrialClockPlaceAtStart(const gool_object *player) {
  vec way;

  if (!LevelHasClock()) { return; }
  way = TimeTrialWayAhead(cur_path->points, cur_path->length, cur_progress >> 8);
  placed.lid = ns.ldat->lid;
  placed.zone = cur_zone->eid;
  placed.spot = TimeTrialClockSpot(placed.lid, &player->trans, &way, LevelFloorAt);
}

static int ClockIsShown() {
  level_ahead_list zones;

  if (!LevelHasClock()) { return 0; }
  LevelAheadListZonesWithObjects(&zones);
  return TimeTrialClockIsShown(&placed, ns.ldat->lid, cur_display_flags, &zones);
}

static void MakeClockOnce() {
  if (clock_is_made) { return; }
  TrialClockMakeModel(&clock_model);
  MadeModelGiveTo(TrialClockFrame(&clock_model), &made_clock, TrialClockHeader(&clock_model), clock_model.polygons);
  clock_is_made = 1;
}

void TrialClockDraw(int32_t alpha) {
  if (!ClockIsShown()) { return; }
  MakeClockOnce();
  clock_object.trans = placed.spot;
  clock_object.rot.x = TweenLerpAngle(last_turn, turn, alpha);
  clock_object.scale.x = clock_object.scale.y = clock_object.scale.z = 0x1000;
  clock_object.colors = reinterpret_cast<zone_header*>(cur_zone->items[0])->player_colors;
  clock_object.status_b = GOOL_FLAG_KEEPS_COLORS;
  GfxTransformSvtxInOutfit(TrialClockFrame(&clock_model), context.ot, &clock_object, 0);
}

/* once a game frame: turn it, unless the game's paused, and draw it */
void TrialClockUpdate(int running) {
  last_turn = turn;
  if (running) { turn = angle12(turn + CLOCK_TURN_A_FRAME); }
  TrialClockDraw(TWEEN_ONE);
}
