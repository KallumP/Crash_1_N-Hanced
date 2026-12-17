#include <string.h>
#include "coop.h"
#include "playablelevel.h"
#include "boxhud.h"
#include "fling.h"
/* the game's, not pc/math.h, which "math.h" would find first. last, as <cmath>,
   which the headers above include, can't be read once sin and cos are its macros */
#include "../math.h"

extern pad pads[2];
extern gool_handle handles[8];

/* each player's own object slot, outside the object pool; player one's is crash's */
gool_object *players[GOOL_PLAYER_COUNT];

coop_camera coop_cam;
coop_spinners spun_by; /* cleared with the object pool */

/* which player's slot obj is, or COOP_NOT_A_PLAYER */
int CoopPlayerIndex(gool_object *obj) {
  int i;

  for (i=0;i<GOOL_PLAYER_COUNT;i++) {
    if (obj == players[i]) { return i; }
  }
  return COOP_NOT_A_PLAYER;
}

int CoopIsPlayer(gool_object *obj) {
  return CoopPlayerIndex(obj) != COOP_NOT_A_PLAYER;
}

/* the player is in the level: their slot holds a live object */
int CoopPlayerInPlay(int idx) {
  return players[idx]->handle.type != 0;
}

/* a player isn't unloaded with the zone the camera leaves behind while the other plays on */
int CoopStaysLoaded(gool_object *obj) {
  return CoopIsPlayer(obj) && CoopPlayerInPlay(COOP_PLAYER_TWO);
}

/* the zone a player stands in, while both play: the camera's may be too far off to hold his floor */
entry *CoopOwnZone(gool_object *obj) {
  if (!CoopStaysLoaded(obj)) { return 0; }
  return obj->zone;
}

static gool_object *ActingPlayer(gool_object *obj) {
  if (CoopIsPlayer(obj)) { return obj; }
  if (CoopIsPlayer(obj->parent)) { return obj->parent; }
  return obj->player;
}

static gool_object *ChildRunning(gool_object *parent, entry *program) {
  gool_object *child;

  for (child=parent->children;child;child=child->sibling) {
    if (child->global == program) { return child; }
  }
  return 0;
}

/* the game keeps one of some things a crash has, like his mask: in co-op, obj gets
   the one belonging to the player it acts for, not whichever player's was kept */
gool_object *CoopPlayersOwn(gool_object *obj, gool_object *stored) {
  gool_object *player, *own;

  if (!stored
    || !CoopIsPlayer(stored->parent)
    || !CoopPlayerInPlay(COOP_PLAYER_TWO))
    return stored;

  player = ActingPlayer(obj);
  if (!CoopIsPlayer(player)) { return stored; }
  own = ChildRunning(player, stored->global);
  if (!own) { return stored; }
  return own;
}

/* each player's mask turns the dark levels' one light off every frame it is unlit,
   so in co-op only the mask holding the light may turn it off */
int CoopKeepsLight(gool_object *holder, gool_object *writer, uint32_t value) {
  if (value
    || !holder
    || writer == holder
    || !CoopPlayerInPlay(COOP_PLAYER_TWO))
    return 0;

  return CoopIsPlayer(holder->parent) && CoopIsPlayer(writer->parent);
}

/* the game draws the dark levels' light round the one mask it keeps; in co-op round the lit one */
gool_object *CoopLightHolder(gool_object *light, gool_object *kept) {
  if (light && CoopPlayerInPlay(COOP_PLAYER_TWO)) { return light; }
  return kept;
}

int CoopAddZone(entry **zones, int count, entry *zone) {
  int idx;

  for (idx=0;idx<count;idx++) {
    if (zones[idx] == zone) { return count; }
  }
  zones[count] = zone;
  return count + 1;
}

gool_colors *CoopZoneColors(gool_object *obj, zone_header *header) {
  if (CoopIsPlayer(obj)) { return &header->player_colors; }
  return &header->object_colors;
}

/* the player's slot in the tween pose table (pc/tween.h), after the objects' */
int CoopPlayerTweenSlot(int idx) {
  return GOOL_OBJECT_COUNT + idx;
}

/* the pads[] entry obj reads: each player their own pad, every other object pad 1's */
int CoopObjectPadPort(gool_object *obj) {
  int player_idx;

  player_idx = CoopPlayerIndex(obj);
  if (player_idx == COOP_NOT_A_PLAYER) { return 0; }
  return player_idx;
}

/* a hud counter (lives, wumpa, crystals, boxes) or a part of one */
int CoopObjectIsOnHud(gool_object *obj) {
  gool_object *top;

  top = obj;
  while (top->parent && top->parent->handle.subtype == GOOL_OBJECT_SUBTYPE)
    top = top->parent;
  return top->parent == reinterpret_cast<gool_object*>(&handles[HUD_HANDLE]);
}

/* every button any player in play presses, as one pad */
static pad CoopEveryPlayersPad() {
  pad every = { 0 };
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (!CoopPlayerInPlay(idx)) { continue; }
    every.tapped |= pads[idx].tapped;
    every.held |= pads[idx].held;
    every.held_prev |= pads[idx].held_prev;
    every.tapped_prev |= pads[idx].tapped_prev;
    every.held_prev2 |= pads[idx].held_prev2;
  }
  return every;
}

/* the buttons obj's code tests: the hud (which opens on triangle) every player's,
   anything else its pad port's */
pad CoopObjectPad(gool_object *obj) {
  if (CoopObjectIsOnHud(obj)) { return CoopEveryPlayersPad(); }
  return pads[CoopObjectPadPort(obj)];
}

/* the player in play nearest trans; player one when no one is in play */
gool_object *CoopNearestPlayer(vec *trans) {
  gool_object *nearest;
  uint32_t nearest_distance, distance;
  int idx;

  nearest = players[0];
  nearest_distance = UINT32_MAX;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (!CoopPlayerInPlay(idx)) { continue; }
    distance = ApxDist(&players[idx]->trans, trans);
    if (distance < nearest_distance) {
      nearest = players[idx];
      nearest_distance = distance;
    }
  }
  return nearest;
}

/* in range (as OutOfRange measures it) of any player in play, not just crash;
   an object near no one has its bound marked invalid, as OutOfRange does for crash */
int CoopObjectNearAnyPlayer(gool_object *obj) {
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (!CoopPlayerInPlay(idx)) { continue; }
    if (!OutOfRange(0, &obj->trans, &players[idx]->trans,
      COOP_NEAR_RANGE_XZ, COOP_NEAR_RANGE_Y, COOP_NEAR_RANGE_XZ)) { return 1; }
  }
  obj->status_a |= GOOL_FLAG_LBOUND_INVALID;
  return 0;
}

/* players never collide with each other, and an object only touches a player
   drawn the same frame as it */
int CoopObjectCanTouchPlayer(gool_object *obj, int player_idx) {
  gool_object *player;

  if (!CoopPlayerInPlay(player_idx)) { return 0; }
  player = players[player_idx];
  if (CoopIsPlayer(obj) && obj != player) { return 0; }
  return obj->anim_stamp == player->anim_stamp;
}

/* the object whose top last stopped each player's fall. a player's collider link
   can't say: it goes to whatever touched him last (a fruit, a crate on the platform) */
static gool_object *stood_on[GOOL_PLAYER_COUNT];

void CoopNoteStoodOn(gool_object *obj, gool_object *top) {
  if (CoopIsPlayer(obj))
    stood_on[CoopPlayerIndex(obj)] = top;
}

static int StandsOn(gool_object *player, gool_object *platform) {
  return stood_on[CoopPlayerIndex(player)] == platform && (player->status_a & GOOL_FLAG_ATOP_OBJECT);
}
static gool_object *OnlyRider(gool_object *obj) {
  gool_object *rider;
  int idx;

  rider = 0;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (!CoopPlayerInPlay(idx) || !StandsOn(players[idx], obj)) { continue; }
    if (rider) { return 0; }
    rider = players[idx];
  }
  return rider;
}

/* an object after a crash goes after the nearest one, but one a single player stands
   on goes after him: a gem platform carries the crash it aims at. a player link its
   script set to something else (a collected fruit's target) stays */
void CoopAimAtAPlayer(gool_object *obj) {
  gool_object *rider;

  if (!CoopIsPlayer(obj->player)) { return; }
  rider = OnlyRider(obj);
  if (rider)
    obj->player = rider;
  else
    obj->player = CoopNearestPlayer(&obj->trans);
}

/*
 * a slider carries the crash it aims at down its slope, then moves onto him, so
 * one slider stays with the first player it carried. in co-op each player has
 * his own: the one the level spawned is player one's, and its child is
 * player two's
 */
int CoopIsSlider(const char *code, int subtype) {
  return subtype == GOOL_SLIDER_SUBTYPE && !strcmp(code, GOOL_SLIDER_CODE);
}

static int SliderIsPlayerTwos(gool_object *slider) {
  return slider->parent->handle.type == GOOL_OBJECT_HANDLE_TYPE;
}

/* whatever its link was: a slider's code never sets it, so there is no script-set
   link to keep, as CoopAimAtAPlayer has to */
void CoopAimSliderAtOwnPlayer(gool_object *slider) {
  if (SliderIsPlayerTwos(slider))
    slider->player = players[COOP_PLAYER_TWO];
  else
    slider->player = players[COOP_PLAYER_ONE];
}

/* with no player two to carry, his slider isn't run: it would move his empty slot */
int CoopSliderIdles(gool_object *slider) {
  return SliderIsPlayerTwos(slider) && !CoopPlayerInPlay(COOP_PLAYER_TWO);
}

/*
 * a moving platform's script carries one crash: the one touching it, or the
 * one it aims at. in co-op the other player standing on it gets whatever the
 * script did to the one it carried
 */

gool_object *CoopOtherRider(gool_object *platform, gool_object *carried) {
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (players[idx] == carried || !CoopPlayerInPlay(idx)) { continue; }
    if (StandsOn(players[idx], platform)) { return players[idx]; }
  }
  return 0;
}

void CoopNoteRiders(gool_object *platform, coop_riders *before) {
  int idx;

  before->platform_trans = platform->trans;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    before->player[idx].trans = players[idx]->trans;
    before->player[idx].status_a = players[idx]->status_a;
    before->player[idx].facing = players[idx]->target_rot.x;
  }
}

static const coop_rider *AsHeWas(const coop_riders *before, gool_object *player) {
  return &before->player[CoopPlayerIndex(player)];
}

static vec MoveSince(const coop_rider *was, gool_object *player) {
  vec delta;

  delta.x = player->trans.x - was->trans.x;
  delta.y = player->trans.y - was->trans.y;
  delta.z = player->trans.z - was->trans.z;
  return delta;
}

static int WasMoved(const coop_riders *before, gool_object *player) {
  vec delta;

  delta = MoveSince(AsHeWas(before, player), player);
  return delta.x || delta.y || delta.z;
}

static void CarryAsTheScriptCarried(gool_object *rider, gool_object *carried,
  const coop_rider *carried_was) {
  vec delta;

  delta = MoveSince(carried_was, carried);
  rider->trans.x += delta.x;
  rider->trans.y += delta.y;
  rider->trans.z += delta.z;
  rider->status_a |= carried->status_a & ~carried_was->status_a;
}

static void CarryTheRiderTheScriptLeft(gool_object *platform, const coop_riders *before) {
  gool_object *carried, *rider;
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    carried = players[idx];
    if (!WasMoved(before, carried)) { continue; }
    rider = CoopOtherRider(platform, carried);
    if (rider && !WasMoved(before, rider))
      CarryAsTheScriptCarried(rider, carried, &before->player[idx]);
    return;
  }
}

/*
 * a turning platform's script (a leaf's) slides the crash touching it, and turns
 * the one it aims at: his facing, and his place about its middle. they are one
 * crash alone, but in co-op they can be one player each, or the one it aims at
 * can be standing beside it. so every player standing on it gets all of it
 */
typedef struct {
  vec about;   /* where the platform is now */
  vec slide;   /* how far its script moved it */
  int32_t angle;
} platform_turn;

/* as a turning platform's script turns its crash (its MTRT instruction, GoolTransform):
   about the y axis, working at a sixteenth of his distance from its middle */
static vec TurnedAbout(vec centre, int32_t angle, vec place) {
  int64_t across_x, across_z, turned_x, turned_z;
  vec turned;

  across_x = (place.x - centre.x) >> 4;
  across_z = (place.z - centre.z) >> 4;
  turned_x = (cos(angle)*across_x + sin(angle)*across_z) >> 12;
  turned_z = (cos(angle)*across_z - sin(angle)*across_x) >> 12;
  turned.x = centre.x + (int32_t)(turned_x << 4);
  turned.y = place.y;
  turned.z = centre.z + (int32_t)(turned_z << 4);
  return turned;
}
static int32_t TurnSince(const coop_riders *before, gool_object *player) {
  return player->target_rot.x - AsHeWas(before, player)->facing;
}

/* a turning platform turns the crash it aims at, and it aims at one standing on it.
   a player turned any other way (knocked back by a shield) was not turned by a platform */
static gool_object *RiderTheScriptTurned(gool_object *platform, const coop_riders *before) {
  gool_object *aimed;

  aimed = platform->player;
  if (!CoopIsPlayer(aimed) || !StandsOn(aimed, platform)) { return 0; }
  if (!TurnSince(before, aimed)) { return 0; }
  return aimed;
}

static int AnyPlayerStandsOn(gool_object *platform) {
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (CoopPlayerInPlay(idx) && StandsOn(players[idx], platform)) { return 1; }
  }
  return 0;
}

static int AnotherPlayerWasMoved(const coop_riders *before, gool_object *player) {
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (players[idx] != player && WasMoved(before, players[idx])) { return 1; }
  }
  return 0;
}

/* as the script does for a crash alone: left as it put him */
static int ScriptCarriedItsOnlyRider(gool_object *platform, const coop_riders *before,
  gool_object *turned) {
  return StandsOn(turned, platform)
    && !CoopOtherRider(platform, turned)
    && !AnotherPlayerWasMoved(before, turned);
}

static uint32_t StatusTheScriptGave(const coop_riders *before) {
  uint32_t given;
  int idx;

  given = 0;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++)
    given |= players[idx]->status_a & ~before->player[idx].status_a;
  return given;
}

static void SlideAndTurnWithPlatform(gool_object *rider, const coop_rider *was,
  const platform_turn *turn) {
  vec slid;

  slid.x = was->trans.x + turn->slide.x;
  slid.y = was->trans.y + turn->slide.y;
  slid.z = was->trans.z + turn->slide.z;
  rider->trans = TurnedAbout(turn->about, turn->angle, slid);
  rider->target_rot.x = was->facing + turn->angle;
}

static void CarryRidersRound(gool_object *platform, const coop_riders *before,
  const platform_turn *turn) {
  gool_object *player;
  uint32_t status_given;
  int idx;

  status_given = StatusTheScriptGave(before);
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    player = players[idx];
    if (!CoopPlayerInPlay(idx) || !StandsOn(player, platform)) { continue; }
    SlideAndTurnWithPlatform(player, &before->player[idx], turn);
    player->status_a |= status_given;
  }
}

void CoopCarryRiders(gool_object *platform, const coop_riders *before) {
  gool_object *turned;
  platform_turn turn;

  if (!AnyPlayerStandsOn(platform)) { return; }
  turned = RiderTheScriptTurned(platform, before);
  if (!turned) {
    CarryTheRiderTheScriptLeft(platform, before);
    return;
  }
  if (ScriptCarriedItsOnlyRider(platform, before, turned)) { return; }
  turn.about = platform->trans;
  turn.slide.x = platform->trans.x - before->platform_trans.x;
  turn.slide.y = platform->trans.y - before->platform_trans.y;
  turn.slide.z = platform->trans.z - before->platform_trans.z;
  turn.angle = TurnSince(before, turned);
  CarryRidersRound(platform, before, &turn);
}
static int32_t EasedLag(int32_t lag) {
  int32_t step;

  step = lag / COOP_CAMERA_EASE;
  if (step == 0) { return 0; } /* too small to ease: it would never close */
  return lag - step;
}

static void KeepAimWhenFollowedChanges(coop_camera *camera, gool_object *followed) {
  camera->lag.x = camera->aim.x - followed->trans.x;
  camera->lag.y = camera->aim.y - followed->trans.y;
  camera->lag.z = camera->aim.z - followed->trans.z;
}

/* call once a frame: each call eases the aim a step nearer followed */
vec CoopCameraStep(coop_camera *camera, gool_object *followed) {
  if (camera->followed && followed != camera->followed)
    KeepAimWhenFollowedChanges(camera, followed);
  camera->followed = followed;
  camera->lag.x = EasedLag(camera->lag.x);
  camera->lag.y = EasedLag(camera->lag.y);
  camera->lag.z = EasedLag(camera->lag.z);
  camera->aim.x = followed->trans.x + camera->lag.x;
  camera->aim.y = followed->trans.y + camera->lag.y;
  camera->aim.z = followed->trans.z + camera->lag.z;
  return camera->aim;
}

void CoopCameraReset(coop_camera *camera) {
  memset(camera, 0, sizeof(*camera));
}

/* the camera sits by whom it follows, so it stays with him until the other comes nearer it */
vec CoopCameraAim(coop_camera *camera, vec *camera_trans) {
  if (CoopPlayerInPlay(COOP_PLAYER_TWO))
    return CoopCameraStep(camera, CoopNearestPlayer(camera_trans));
  CoopCameraReset(camera);
  camera->followed = players[0];
  camera->aim = players[0]->trans;
  return camera->aim;
}

static int IsFramed(int idx) {
  return CoopPlayerInPlay(idx) && !(players[idx]->state_flags & COOP_DYING_STATE_FLAG);
}

/* halfway between both players, so neither walks off the side of the screen, but
   no further from the aim than its reach, so the one the camera follows never does */
int32_t CoopFramedX(vec *aim, vec *camera_trans) {
  int32_t middle, reach;

  if (!IsFramed(COOP_PLAYER_ONE) || !IsFramed(COOP_PLAYER_TWO)) { return aim->x; }
  middle = players[COOP_PLAYER_ONE]->trans.x / 2 + players[COOP_PLAYER_TWO]->trans.x / 2;
  reach = (int32_t)((int64_t)ApxDist(aim, camera_trans) * COOP_FRAME_REACH_PERCENT / 100);
  return limit(middle, aim->x - reach, aim->x + reach);
}

/* the checkpoint is player one's: a player two running crash's script never saves it */
int CoopMaySaveLevelState(gool_object *obj) {
  return CoopPlayerIndex(obj) != COOP_PLAYER_TWO;
}

/*
 * each crash counts the tokens he collects himself, and only player one's
 * count starts a bonus round. in co-op every token is player one's, so the
 * players collect a level's three between them
 */
static int IsTokenPickup(const char *sender_code, uint32_t event) {
  return event == GOOL_EVENT_TOKEN && !strcmp(sender_code, GOOL_PICKUP_CODE);
}

gool_object *CoopTokenKeeper(const char *sender_code, gool_object *collector,
  uint32_t event) {
  if (CoopPlayerIndex(collector) != COOP_PLAYER_TWO) { return collector; }
  if (!IsTokenPickup(sender_code, event)) { return collector; }
  return players[COOP_PLAYER_ONE];
}

/* a demo plays back one pad: player two would stand still, and could hold the camera */
int CoopPlayerTwoJoins(int two_players, int on_title, int in_demo) {
  return two_players && !on_title && !in_demo;
}

int CoopDrawnAsPlayer(gool_object *obj, gool_object *title_follower) {
  if (title_follower && obj == title_follower) { return COOP_PLAYER_TWO; }
  return CoopPlayerIndex(obj);
}

/*
 * a screen that isn't a playable level draws crash, if at all, from other objects: the
 * title's show him as the game's mascot, but for those showing the players
 */
int CoopScreenShowsOutfits(int lid, int title_shows_players) {
  return IsPlayableLevel(lid) || title_shows_players;
}

/* on the hog levels player two takes the hog's place, with player one on his shoulders (see ride.h) */
int CoopPlayerTwoCarries(int two_players, int lid, int in_demo) {
  return two_players && !in_demo && (lid == LID_HOGWILD || lid == LID_WHOLEHOG);
}

static uint32_t RideButtons(uint32_t rider, uint32_t carrier) {
  return (rider & ~PAD_CROSS) | (carrier & PAD_CROSS);
}

pad CoopRidePad(pad rider, pad carrier) {
  pad ride;

  ride.tapped = RideButtons(rider.tapped, carrier.tapped);
  ride.held = RideButtons(rider.held, carrier.held);
  ride.held_prev = RideButtons(rider.held_prev, carrier.held_prev);
  ride.tapped_prev = RideButtons(rider.tapped_prev, carrier.tapped_prev);
  ride.held_prev2 = RideButtons(rider.held_prev2, carrier.held_prev2);
  return ride;
}

vec CoopSpawnBeside(vec player_one_spot, int (*has_floor)(vec *trans)) {
  vec spot;
  int32_t distance;

  for (distance=COOP_BESIDE_DISTANCE;distance>0;distance-=COOP_BESIDE_STEP) {
    spot = player_one_spot;
    spot.x += distance;
    if ((*has_floor)(&spot)) { return spot; }
  }
  return player_one_spot; /* unchecked: he's standing on it */
}

static int WithinABox(int32_t a, int32_t b) {
  return abs(a - b) < COOP_SPOT_REACH;
}

static int IsWithinABoxOf(vec a, vec b) {
  return WithinABox(a.x, b.x) && WithinABox(a.y, b.y) && WithinABox(a.z, b.z);
}

const coop_spawn_spot *CoopSpawnSpot(const coop_spawn_spot *spots, int count, int lid,
  vec player_one_spot) {
  int idx;

  for (idx=0;idx<count;idx++) {
    if (spots[idx].lid != lid) { continue; }
    if (IsWithinABoxOf(player_one_spot, spots[idx].one)) { return &spots[idx]; }
  }
  return 0;
}

vec CoopPlayerTwoSpawn(const coop_spawn_spot *spots, int count, int lid,
  vec player_one_spot, int (*has_floor)(vec *trans)) {
  const coop_spawn_spot *spot;
  vec player_two_spot;

  spot = CoopSpawnSpot(spots, count, lid, player_one_spot);
  if (!spot) { return CoopSpawnBeside(player_one_spot, has_floor); }
  player_two_spot.x = player_one_spot.x + spot->two.x;
  player_two_spot.y = player_one_spot.y + spot->two.y;
  player_two_spot.z = player_one_spot.z + spot->two.z;
  return player_two_spot;
}

static int IsDying(gool_object *player) {
  if (player->state == COOP_END_PAD_STATE) { return 0; }
  return (player->state_flags & COOP_DYING_STATE_FLAG) != 0;
}

int CoopOneDiesWhileAnotherPlays(void) {
  int idx, dying, playing;

  dying = 0;
  playing = 0;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (!CoopPlayerInPlay(idx)) { continue; }
    if (IsDying(players[idx]))
      dying = 1;
    else
      playing = 1;
  }
  return dying && playing;
}

/* the display flags to show: those from before a death, while someone plays on */
uint32_t CoopViewFlags(coop_view *view, uint32_t flags, int one_dies_while_another_plays) {
  if (one_dies_while_another_plays) { return view->before_death; }
  view->before_death = flags;
  return flags;
}

static int IsPoolSlot(int slot) {
  return slot >= 0 && slot < GOOL_OBJECT_COUNT;
}

void CoopSpinnersClear(coop_spinners *spinners) {
  int slot;

  for (slot=0;slot<GOOL_OBJECT_COUNT;slot++)
    spinners->spinner[slot] = COOP_NOT_A_PLAYER;
}

int CoopSpinnerOf(const coop_spinners *spinners, int slot) {
  if (!IsPoolSlot(slot)) { return COOP_NOT_A_PLAYER; }
  return spinners->spinner[slot];
}

void CoopForgetSpinner(coop_spinners *spinners, int slot) {
  if (IsPoolSlot(slot))
    spinners->spinner[slot] = COOP_NOT_A_PLAYER;
}

void CoopKeepSpinner(coop_spinners *spinners, int slot, gool_object *sender,
  uint32_t event, uint32_t category, int taken) {
  if (event != GOOL_EVENT_SPIN_HIT || category != FLING_ENEMY || !taken) { return; }
  if (!CoopIsPlayer(sender) || !IsPoolSlot(slot)) { return; }
  spinners->spinner[slot] = CoopPlayerIndex(sender);
}

static int IsInvincible(gool_object *player) {
  return player->invincibility_state >= COOP_INVINCIBLE_STATE_FIRST
    && player->invincibility_state <= COOP_INVINCIBLE_STATE_LAST;
}

/* as the game decides who a hit can find (GoolFindNearestObject), and a dying player too */
int CoopPlayerTakesHit(gool_object *player) {
  if (player->state_flags & COOP_DYING_STATE_FLAG) { return 0; }
  if (IsInvincible(player)) { return 0; }
  return !(player->status_c & COOP_HIT_PROOF_STATUS);
}

/* the other player, if nearer the enemy flung from slot than what it found and he'd take its hit; or 0 */
gool_object *CoopFlungTarget(int friendly_fire, const coop_spinners *spinners,
  int slot, gool_object *flung, int32_t found_dist) {
  gool_object *other;
  int spinner, idx;

  if (!friendly_fire) { return 0; }
  spinner = CoopSpinnerOf(spinners, slot);
  if (spinner == COOP_NOT_A_PLAYER) { return 0; }
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (idx == spinner || !CoopPlayerInPlay(idx)) { continue; }
    other = players[idx];
    if (!CoopPlayerTakesHit(other)) { continue; }
    if ((int32_t)ApxDist(&flung->trans, &other->trans) < found_dist) { return other; }
  }
  return 0;
}

/* the event the object in sender_slot sends recipient: a spun enemy's fling into a player is an enemy's hit */
uint32_t CoopFlungEventFor(const coop_spinners *spinners, int sender_slot,
  gool_object *recipient, uint32_t event) {
  if (event != GOOL_EVENT_FLING || !CoopIsPlayer(recipient)) { return event; }
  if (CoopSpinnerOf(spinners, sender_slot) == COOP_NOT_A_PLAYER) { return event; }
  return GOOL_EVENT_HIT;
}
