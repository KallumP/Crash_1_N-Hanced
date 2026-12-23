#include <string.h>
#include "coop.h"
#include "playablelevel.h"
#include "boxhud.h"
#include "fling.h"
#include "gool_children.h"
#include "titlestate.h"
/* the game's, not pc/math.h, which "math.h" would find first. last, as <cmath>,
   which the headers above include, can't be read once sin and cos are its macros */
#include "../math.h"

extern pad pads[2];
extern gool_handle handles[8];

/* each player's own object slot, outside the object pool; player one's is crash's */
gool_object *players[GOOL_PLAYER_COUNT];

coop_camera coop_cam;
coop_spinners spun_by; /* cleared with the object pool */
coop_respawns respawns;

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

/* the player obj is, or whose object it's under (his mask); 0 if none */
gool_object *CoopPlayerOf(gool_object *obj) {
  while (obj && obj->handle.subtype == GOOL_OBJECT_SUBTYPE) {
    if (CoopIsPlayer(obj)) { return obj; }
    obj = obj->parent;
  }
  return 0;
}

/* the player is in the level and playing: not waiting to respawn */
int CoopPlayerInPlay(int idx) {
  return CoopPlayerInLevel(idx) && !respawns.waiting[idx];
}

/* the player's slot holds a live object, playing or waiting to respawn */
int CoopPlayerInLevel(int idx) {
  return players[idx]->handle.type != 0;
}

/* a player isn't unloaded with the zone the camera leaves behind while the other plays on */
int CoopStaysLoaded(gool_object *obj) {
  return CoopIsPlayer(obj) && CoopPlayerInLevel(COOP_PLAYER_TWO);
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

/* the game keeps one of some things a crash has, like his mask: in co-op, obj gets
   the one belonging to the player it acts for, not whichever player's was kept */
gool_object *CoopPlayersOwn(gool_object *obj, gool_object *stored) {
  gool_object *player, *own;

  if (!stored
    || !stored->global
    || !CoopIsPlayer(stored->parent)
    || !CoopPlayerInLevel(COOP_PLAYER_TWO))
    return stored;

  player = ActingPlayer(obj);
  if (!CoopIsPlayer(player)) { return stored; }
  own = GoolChildRunning(player, stored->global->eid);
  if (!own) { return stored; }
  return own;
}

/* each player's mask turns the dark levels' one light off every frame it is unlit,
   so in co-op only the mask holding the light may turn it off */
int CoopKeepsLight(gool_object *holder, gool_object *writer, uint32_t value) {
  if (value
    || !holder
    || writer == holder
    || !CoopPlayerInLevel(COOP_PLAYER_TWO))
    return 0;

  return CoopIsPlayer(holder->parent) && CoopIsPlayer(writer->parent);
}

/* the game draws the dark levels' light round the one mask it keeps; in co-op round the lit one */
gool_object *CoopLightHolder(gool_object *light, gool_object *kept) {
  if (light && CoopPlayerInLevel(COOP_PLAYER_TWO)) { return light; }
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
  if (stood_on[CoopPlayerIndex(player)] != platform) { return 0; }
  return (player->status_a & GOOL_FLAG_ATOP_OBJECT) != 0;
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
  return SliderIsPlayerTwos(slider) && !CoopPlayerInLevel(COOP_PLAYER_TWO);
}

/*
 * a platform's script carries one crash: it slides the one touching it (its collider),
 * and a turning platform (a leaf) turns the one it aims at. in co-op those can be two
 * players, and a second rider gets neither. so each player standing on it is given both
 */
void CoopNotePlayers(gool_object *platform, coop_players_before *before) {
  int idx;

  before->platform_trans = platform->trans;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    before->player[idx].trans = players[idx]->trans;
    before->player[idx].status_a = players[idx]->status_a;
    before->player[idx].heading = players[idx]->target_rot.x;
  }
}

typedef struct {
  gool_object *slid_player;
  gool_object *turned_rider;
  vec slide;
  int32_t turn_angle;
  int32_t pull; /* how far out its turn leaves a crash, of PULL_NONE */
  uint32_t status;
} platform_carry;

#define PULL_NONE 0x1000
/* nearer the middle than this, a place is too coarse to tell a pull from (a sixth of a box) */
#define PULL_LEAST_REACH 0x4000

static vec Sum(vec a, vec b) {
  vec sum;

  sum.x = a.x + b.x;
  sum.y = a.y + b.y;
  sum.z = a.z + b.z;
  return sum;
}

static vec Difference(vec a, vec b) {
  vec difference;

  difference.x = a.x - b.x;
  difference.y = a.y - b.y;
  difference.z = a.z - b.z;
  return difference;
}

static const coop_player_before *PlayerBefore(const coop_players_before *before,
  gool_object *player) {
  return &before->player[CoopPlayerIndex(player)];
}

static int WasMoved(const coop_players_before *before, gool_object *player) {
  vec moved;

  moved = Difference(player->trans, PlayerBefore(before, player)->trans);
  return moved.x || moved.y || moved.z;
}

static uint32_t StatusGivenSince(const coop_players_before *before, gool_object *player) {
  return player->status_a & ~PlayerBefore(before, player)->status_a;
}

static int32_t TurnedSince(const coop_players_before *before, gool_object *player) {
  return player->target_rot.x - PlayerBefore(before, player)->heading;
}

/* a turning platform aims at a crash standing on it (CoopAimAtAPlayer). a player
   turned any other way (knocked back by a shield) was not turned by a platform */
static gool_object *RiderTheScriptTurned(gool_object *platform,
  const coop_players_before *before) {
  gool_object *aimed;

  aimed = platform->player;
  if (!CoopIsPlayer(aimed) || !StandsOn(aimed, platform)) { return 0; }
  if (!TurnedSince(before, aimed)) { return 0; }
  return aimed;
}

static gool_object *PlayerMovedOtherThan(const coop_players_before *before,
  gool_object *turned_rider) {
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (!CoopPlayerInPlay(idx) || players[idx] == turned_rider) { continue; }
    if (WasMoved(before, players[idx])) { return players[idx]; }
  }
  return 0;
}

/* the rider it turned moved either way, so he was slid only if he is the one touching it */
static gool_object *PlayerTheScriptSlid(gool_object *platform,
  const coop_players_before *before, gool_object *turned_rider) {
  gool_object *moved;

  moved = PlayerMovedOtherThan(before, turned_rider);
  if (moved) { return moved; }
  if (turned_rider && platform->collider == turned_rider) { return turned_rider; }
  return 0;
}

/* how far a player it only slid moved. one it also turned can't say, so then how far
   the platform itself moved */
static vec SlideTheScriptGave(gool_object *platform, const coop_players_before *before,
  const platform_carry *carry) {
  if (carry->slid_player == carry->turned_rider)
    return Difference(platform->trans, before->platform_trans);
  return Difference(carry->slid_player->trans, PlayerBefore(before, carry->slid_player)->trans);
}

/* as a turning platform's script turns its crash (its MTRT instruction, GoolTransform):
   about the y axis, working at a sixteenth of his distance from its middle */
static vec TurnedAbout(vec centre, int32_t angle, int32_t pull, vec place) {
  int64_t across_x, across_z, turned_x, turned_z;
  vec turned;

  across_x = (((place.x - centre.x) >> 4) * (int64_t)pull) >> 12;
  across_z = (((place.z - centre.z) >> 4) * (int64_t)pull) >> 12;
  turned_x = (cos(angle)*across_x + sin(angle)*across_z) >> 12;
  turned_z = (cos(angle)*across_z - sin(angle)*across_x) >> 12;
  turned.x = centre.x + (int32_t)(turned_x << 4);
  turned.y = place.y;
  turned.z = centre.z + (int32_t)(turned_z << 4);
  return turned;
}

static int64_t AcrossProduct(vec a, vec b) {
  return (int64_t)a.x*b.x + (int64_t)a.z*b.z;
}

/* a turning platform's script also draws its crash towards its middle as it turns him
   (a leaf by 1.6% a frame). how far is in its code, so it is measured from the rider it
   turned: how far out it left him, over how far out the turn alone would have */
static int32_t PullTheScriptGave(gool_object *platform, const coop_players_before *before,
  const platform_carry *carry) {
  vec came_from, unpulled, left_at;
  int64_t reach_squared;

  came_from = PlayerBefore(before, carry->turned_rider)->trans;
  if (carry->slid_player == carry->turned_rider)
    came_from = Sum(came_from, carry->slide);
  unpulled = TurnedAbout(platform->trans, carry->turn_angle, PULL_NONE, came_from);
  unpulled = Difference(unpulled, platform->trans);
  left_at = Difference(carry->turned_rider->trans, platform->trans);
  reach_squared = AcrossProduct(unpulled, unpulled);
  if (reach_squared < (int64_t)PULL_LEAST_REACH*PULL_LEAST_REACH) { return PULL_NONE; }
  return (int32_t)(AcrossProduct(left_at, unpulled)*PULL_NONE / reach_squared);
}
static platform_carry CarryTheScriptGave(gool_object *platform,
  const coop_players_before *before) {
  platform_carry carry = { 0 };

  carry.pull = PULL_NONE;
  carry.turned_rider = RiderTheScriptTurned(platform, before);
  carry.slid_player = PlayerTheScriptSlid(platform, before, carry.turned_rider);
  if (carry.slid_player) {
    carry.slide = SlideTheScriptGave(platform, before, &carry);
    carry.status = StatusGivenSince(before, carry.slid_player);
  }
  if (carry.turned_rider) {
    carry.turn_angle = TurnedSince(before, carry.turned_rider);
    carry.pull = PullTheScriptGave(platform, before, &carry);
  }
  return carry;
}

static int ScriptGaveHimAll(gool_object *rider, const coop_players_before *before,
  const platform_carry *carry) {
  if (!carry->turned_rider) { return WasMoved(before, rider); }
  if (rider != carry->turned_rider) { return 0; }
  return !carry->slid_player || carry->slid_player == rider;
}

static void RideAlong(gool_object *rider, const coop_player_before *was, gool_object *platform,
  const platform_carry *carry) {
  rider->trans = Sum(was->trans, carry->slide);
  rider->status_a |= carry->status;
  if (!carry->turned_rider) { return; }
  rider->trans = TurnedAbout(platform->trans, carry->turn_angle, carry->pull, rider->trans);
  rider->target_rot.x = was->heading + carry->turn_angle;
}

void CoopCarryRiders(gool_object *platform, const coop_players_before *before) {
  platform_carry carry;
  gool_object *rider;
  int idx;

  if (CoopIsPlayer(platform) || !CoopPlayerInPlay(COOP_PLAYER_TWO)) { return; }
  carry = CarryTheScriptGave(platform, before);
  if (!carry.slid_player && !carry.turned_rider) { return; }
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    rider = players[idx];
    if (!CoopPlayerInPlay(idx) || !StandsOn(rider, platform)) { continue; }
    if (ScriptGaveHimAll(rider, before, &carry)) { continue; }
    RideAlong(rider, &before->player[idx], platform, &carry);
  }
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

int CoopDrawnAsPlayer(gool_object *obj, gool_object *follower) {
  if (follower && obj == follower) { return COOP_PLAYER_TWO; }
  return CoopPlayerIndex(obj);
}

static int TitleScreenShowsOutfits(int two_players, int title_screen) {
  switch (title_screen) {
  case TITLE_STATE_MAP: return 1;
  case TITLE_STATE_GAME_OVER: return 1;
  case TITLE_STATE_MAIN_MENU: return two_players; /* a lone crash there is the game's mascot */
  default: return 0;
  }
}

int CoopScreenShowsOutfits(int two_players, int lid, int title_screen) {
  if (lid == LID_TITLE) { return TitleScreenShowsOutfits(two_players, title_screen); }
  return IsPlayableLevel(lid) || lid == LID_LEVELEND;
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

int CoopPlayerIsDying(gool_object *player) {
  if (player->state == COOP_END_PAD_STATE) { return 0; }
  return (player->state_flags & COOP_DYING_STATE_FLAG) != 0;
}

int CoopOneDiesWhileAnotherPlays(void) {
  int idx, dying, playing;

  dying = 0;
  playing = 0;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    if (!CoopPlayerInPlay(idx)) { continue; }
    if (CoopPlayerIsDying(players[idx]))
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

/* a death fades the screen to black (a negative fade) to cover the level's restart. the death
   script waits for its fade to end before asking for the restart, so the fade runs, undrawn */
int CoopHidesFade(int fade, int respawn_on, int one_dies_while_another_plays) {
  return fade < 0 && respawn_on && one_dies_while_another_plays;
}

void CoopRespawnsClear(coop_respawns *waits) {
  memset(waits, 0, sizeof(*waits));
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
