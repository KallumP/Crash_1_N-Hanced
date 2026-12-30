/*
 * first and third person in the game: the look, kept each game frame. see
 * firstperson.h and thirdperson.h
 */
#include <string.h>
#include <SDL2/SDL.h>
#include "firstperson.h"
#include "thirdperson.h"
#include "coop.h"
#include "playablelevel.h"
#include "tween.h"
#include "gamepad.h"
#include "replay.h"
#include "pad.h"
#include "settings.h"
#include "globals.h"
#include "gool.h"
#include "level.h"
#include "ns.h"
#include "gfx/soft.h"
#include "gfx/gl.h"
#include "gfx/halo.h"
#include "standin.h"
#include "ride.h"
#include "solid.h"
#include "gool_object_kind.h"

extern ns_struct ns;
extern entry *cur_zone;
extern zone_path *cur_path;
extern gool_object *crash;
extern int paused;
extern sw_transform_struct params;
extern uint32_t frames_elapsed;

static first_person_look look;
static first_person_mouse mouse;
static int applies; /* this game frame */
static int mouse_captured;
static vec last_trans; /* player one's, the game frame before */
static vec lead_trans; /* where player one will be after this game frame, if he carries on */
static vec head_before, head_now; /* the third person camera was placed round, last game frame and this */
static int manually_controlled_camera;

/* what the view took the place of */
static struct {
  cam_state cam;
  uint32_t screen_proj;
} games_own;

static int AppliesThisFrame(void) {
  first_person_scene scene;

  if (!crash || !cur_path) { return 0; }
  scene.setting_on = ThirdPersonOrFirstPersonIsOn(&game_settings);
  scene.in_level = IsPlayableLevel(ns.ldat->lid);
  scene.cam_mode = cur_path->cam_mode;
  scene.death_cam = (cur_display_flags & GOOL_FLAG_SPIN_DEATH) != 0;
  scene.in_demo = pbak_state != 0;
  return FirstPersonApplies(&scene);
}

/* captured, the mouse has no pointer and reports only how far it moved */
static void CaptureMouse(int capture) {
  if (capture == mouse_captured) { return; }
  SDL_SetRelativeMouseMode((SDL_bool)capture);
  SDL_GetRelativeMouseState(0, 0); /* what it moved before now isn't a look */
  mouse_captured = capture;
}

static void LookWithMouse(void) {
  int moved_x, moved_y;

  SDL_GetRelativeMouseState(&moved_x, &moved_y);
  FirstPersonMouseLook(&look, &mouse, moved_x, moved_y, game_settings.look_sensitivity);
}

static void LookWithStick(void) {
  int stick_x, stick_y;

  stick_x = GamepadAxis(PAD_PLAYER_ONE, SDL_CONTROLLER_AXIS_RIGHTX);
  stick_y = GamepadAxis(PAD_PLAYER_ONE, SDL_CONTROLLER_AXIS_RIGHTY);
  FirstPersonStickLook(&look, stick_x, stick_y, game_settings.look_sensitivity);
}

static int PlayerTurnsLook(void) {
  return FirstPersonPlayerTurnsLook(applies, paused, ReplayIsPlaying());
}

static replay_look LookToRecord(void) {
  replay_look recorded;

  recorded.yaw = look.yaw;
  recorded.pitch = look.pitch;
  return recorded;
}

static void LookAsReplayed(void) {
  replay_look recorded;

  if (!ReplayLook(&recorded)) { return; }
  look.yaw = recorded.yaw;
  look.pitch = recorded.pitch;
  ThirdPersonKeepLookInRange(&look, &game_settings);
}

/*
 * once a game frame, just before its inputs are recorded: the mouse and
 * stick turn the look for the next game frame, as the buttons read then are
 * the next's, and it's recorded with them. a replay's look is its recording's
 */
void FirstPersonGameLookAround(void) {
  if (PlayerTurnsLook()) {
    LookWithMouse();
    LookWithStick();
    ThirdPersonKeepLookInRange(&look, &game_settings);
  }
  if (applies) { ReplaySetLook(LookToRecord()); } /* a replay's too, as the run can be carried on from it */
}

static int PlayerWasPlaced(void) {
  return TweenJumpedFurther(&last_trans, &crash->trans, TWEEN_JUMP);
}

/* 0 while he shows something other than a frame of a model */
static entry *ShownAnimation(gool_object *obj) {
  gool_anim *anim;
  entry *shown;

  anim = obj->anim_seq;
  if (!anim || anim->type != GOOL_ANIM_TYPE_VTX) { return 0; }
  shown = NSLookup(&anim->v.eid);
  if (ISERRORCODE(shown) || shown->type != STANDIN_ANIM_TYPE) { return 0; }
  return shown;
}

static int PlayerSpins(void) {
  entry *shown;

  shown = ShownAnimation(crash);
  if (!shown) { return 0; }
  return StandInCrashSpins(NSEIDToString(shown->eid));
}

static void PlaceFirstPersonCamera(void) {
  first_person_look shaken;

  shaken = FirstPersonShaken(&look, PlayerSpins(), frames_elapsed);
  cam.trans = FirstPersonEye(&crash->trans);
  cam.rot = FirstPersonViewRot(&shaken);
}

#define OCTREE_LEAVES_MAX 512 /* ZoneQueryOctree stops at this many */
/* the results start with the zone's rect, as long as this many results */
#define OCTREE_RECT_RESULTS (int)(sizeof(zone_query_result_rect) / sizeof(zone_query_result))
static zone_query_result octree_results[OCTREE_RECT_RESULTS + OCTREE_LEAVES_MAX];

static int ZoneSolidAt(zone_rect *z_rect, const vec *point) {
  zone_query_results *results;
  bound at;
  int i, count;

  results = reinterpret_cast<zone_query_results*>(octree_results);
  at.p1 = *point;
  at.p2 = *point;
  count = ZoneQueryOctree(z_rect, &at, results) - OCTREE_RECT_RESULTS;
  for (i=0;i<count;i++) {
    if (ThirdPersonLeafIsSolid(results->r[i].node)) { return 1; }
  }
  return 0;
}

/* outside the current zone and its neighbours is open air */
static int LevelSolidAt(const vec *point, void *context) {
  entry *zone;

  zone = ZoneFindNeighbor(cur_zone, const_cast<vec*>(point));
  if (ISERRORCODE(zone)) { return 0; }
  return ZoneSolidAt(reinterpret_cast<zone_rect*>(zone->items[1]), point);
}

static const third_person_solid level_solid = { LevelSolidAt, nullptr };

static void PlaceThirdPersonCamera(void) {
  head_before = head_now;
  head_now = FirstPersonEye(&lead_trans);
  cam.rot = FirstPersonViewRot(&look);
  cam.trans = ThirdPersonPlacedCamera(&head_now, &cam.rot, &level_solid);
}

static void PlaceCamera(void) {
  if (ThirdPersonIsOn(&game_settings)) {
    PlaceThirdPersonCamera();
  } else {
    PlaceFirstPersonCamera();
  }
}

static void MakeViewTheCamera(void) {
  games_own.cam = cam;
  games_own.screen_proj = GfxGetScreenProj();
  PlaceCamera();
  GfxSetScreenProj(FIRST_PERSON_SCREEN_PROJ);
  SwDrawEveryPolygon(&params, FIRST_PERSON_NEAR);
  SwDrawAsSeenFromAPlayersEyes(&params);
  manually_controlled_camera = 1;
}

/* once a game frame, after the camera's own update */
void FirstPersonGameUpdate(void) {
  int applied, started_again;

  applied = applies;
  applies = AppliesThisFrame();
  CaptureMouse(PlayerTurnsLook());
  if (!applies) { return; }
  LookAsReplayed();
  started_again = FirstPersonLookStartsAgain(applied, PlayerWasPlaced());
  if (started_again) {
    look = ThirdPersonStartingLook(&game_settings, &cam.rot);
  }
  lead_trans = ThirdPersonLeadPosition(&crash->trans, &last_trans, started_again);
  last_trans = crash->trans;
  MakeViewTheCamera();
}

/* once a game frame, when it and the frames between it and the next are drawn */
void FirstPersonGameGiveCameraBack(void) {
  if (!manually_controlled_camera) { return; }
  cam = games_own.cam;
  GfxSetScreenProj(games_own.screen_proj);
  SwDrawSortLists(&params);
  manually_controlled_camera = 0;
}

const cam_state *FirstPersonGameOwnCamera(void) {
  if (manually_controlled_camera) { return &games_own.cam; }
  return &cam;
}

/* this game frame, whether or not the eye is the camera just now */
int FirstPersonGameApplies(void) {
  return applies;
}

int FirstPersonGameManuallyControlledCamera(void) {
  return manually_controlled_camera;
}

static int FirstPersonCameraOn(void) {
  return ThirdPersonFirstPersonCameraOn(manually_controlled_camera, &game_settings);
}

int FirstPersonGameSkySplitRow(int levels_own_row, int rows) {
  return FirstPersonSkySplitRow(
    manually_controlled_camera,
    levels_own_row,
    cam.rot.y,
    GfxGetScreenProj(),
    rows);
}

/* player one, on the hog levels */
static int HasMount(gool_object *obj) {
  if (CoopPlayerIndex(obj) != COOP_PLAYER_ONE) { return 0; }
  return RideHasMount(ns.ldat->lid, CoopIsCarried(obj), StandInTakesPlaceOf(COOP_PLAYER_ONE));
}

int FirstPersonGameHidesPlayer(gool_object *obj) {
  int player_idx;

  player_idx = CoopPlayerIndex(obj);
  return FirstPersonHidesPlayer(FirstPersonCameraOn(), player_idx, HasMount(obj));
}

static int ThirdPersonViewOn(void) {
  return manually_controlled_camera && ThirdPersonIsOn(&game_settings);
}

static int ModelIsMissing(gool_object *obj) {
  gool_anim *anim;

  anim = obj->anim_seq;
  return anim->type == GOOL_ANIM_TYPE_VTX && ISERRORCODE(NSLookup(&anim->v.eid));
}

static third_person_object AsThirdPersonSees(gool_object *obj) {
  third_person_object seen;

  seen.view_on = ThirdPersonViewOn();
  seen.is_player = CoopPlayerIndex(obj) != COOP_NOT_A_PLAYER;
  seen.on_screen_plane = GoolIsOnScreenPlane(obj->status_b);
  seen.model_missing = ModelIsMissing(obj);
  seen.category = GoolObjectHeader(obj)->category;
  return seen;
}

static int CameraIsInsidePlayerOne(gool_object *obj) {
  if (!ThirdPersonViewOn() || CoopPlayerIndex(obj) != COOP_PLAYER_ONE) { return 0; }
  return ThirdPersonCameraHidesPlayer(&cam.trans, &head_now);
}

/* his head, and his middle, as his body below his head can be hidden too */
static int IsBetweenCameraAndPlayerOne(gool_object *obj) {
  bound box;
  vec middle;

  GoolObjectTurnedBound(obj, &box);
  middle = head_now;
  middle.y -= FIRST_PERSON_EYE_HEIGHT / 2;
  return ThirdPersonBoundCrossesLine(&box, &cam.trans, &head_now)
    || ThirdPersonBoundCrossesLine(&box, &cam.trans, &middle);
}

int FirstPersonGameLeavesOut(gool_object *obj) {
  third_person_object seen;

  if (CameraIsInsidePlayerOne(obj)) { return 1; }
  seen = AsThirdPersonSees(obj);
  if (!ThirdPersonMayLeaveOut(&seen)) { return 0; }
  return IsBetweenCameraAndPlayerOne(obj);
}

#define CRASH_STANDING_ANIM "WiS1V"

/* 0 in a level without it */
static svtx_frame *CrashStandingFrame(void) {
  eid_t eid;
  entry *anim;

  eid = NSStringToEID(CRASH_STANDING_ANIM);
  anim = NSLookup(&eid);
  if (ISERRORCODE(anim)) { return 0; }
  return reinterpret_cast<svtx_frame*>(anim->items[0]);
}

static int ShowsSnout(void) {
  return FirstPersonShowsSnout(
    game_settings.show_snout,
    StandInIsCrash(&game_settings.models[COOP_PLAYER_ONE]));
}

static ang ViewTippedUpForSnout(void) {
  ang tipped;

  tipped = cam.rot;
  tipped.y += FIRST_PERSON_SNOUT_TILT;
  return tipped;
}

/* another model's vertices are others, so its animations have no nose's tip to go by */
static int IsOfTheSameModel(svtx_frame *frame, svtx_frame *other) {
  return NSLookup(&frame->tgeo) == NSLookup(&other->tgeo);
}

static int32_t SnoutDip(svtx_frame *standing, gool_object *obj) {
  entry *shown;
  svtx_frame *const *frames;
  int frame;

  shown = ShownAnimation(obj);
  if (!shown) { return 0; }
  frames = reinterpret_cast<svtx_frame *const *>(shown->items);
  frame = obj->anim_frame >> 8;
  if (!IsOfTheSameModel(frames[frame], standing)) { return 0; }
  return FirstPersonSnoutDip(frames, shown->item_count, frame);
}

static void DrawSnoutOf(svtx_frame *standing, void *ot, gool_object *obj) {
  params.draws_polygon = FirstPersonPolygonIsOfSnout;
  GfxTransformSvtx(standing, ot, obj);
  params.draws_polygon = 0;
}

static tween_pose SnoutPose(svtx_frame *standing, gool_object *obj) {
  tween_pose at_eye;
  ang view_rotation;

  view_rotation = ViewTippedUpForSnout();
  at_eye = FirstPersonSnoutModelPose(&cam.trans, &view_rotation);
  at_eye.trans.y -= SnoutDip(standing, obj);
  return at_eye;
}

static void DrawSnoutPosed(
    svtx_frame *standing, void *ot, gool_object *obj, tween_pose *pose) {
  tween_pose own;
  uint32_t status_b;

  GoolObjectPose(obj, &own);
  status_b = obj->status_b;
  GoolSetObjectPose(obj, pose);
  /* his feet, which he's placed by, are behind the eye */
  obj->status_b |= GOOL_FLAG_DRAWN_HOWEVER_NEAR;
  DrawSnoutOf(standing, ot, obj);
  obj->status_b = status_b;
  GoolSetObjectPose(obj, &own);
}

void FirstPersonGameDrawSnout(gool_object *obj, void *ot) {
  svtx_frame *standing;
  tween_pose at_eye;

  if (!ShowsSnout()) { return; }
  standing = CrashStandingFrame();
  if (!standing) { return; }
  at_eye = SnoutPose(standing, obj);
  DrawSnoutPosed(standing, ot, obj, &at_eye);
}

int FirstPersonGameDrawsOnlyMount(gool_object *obj) {
  int player_idx;

  player_idx = CoopPlayerIndex(obj);
  if (!HasMount(obj)) { return 0; }
  return FirstPersonCameraFollows(FirstPersonCameraOn(), player_idx);
}

static int DrawsBackOfPillar(gool_object *obj) {
  const char *code;

  code = NSEIDToString(obj->global->eid);
  return FirstPersonDrawsBackOfPillar(manually_controlled_camera, ns.ldat->lid, code);
}

static int DrawsBackOf(gool_object *obj) {
  gool_header *header;

  header = GoolObjectHeader(obj);
  if (DrawsBackOfPillar(obj)) { return 1; }
  return FirstPersonDrawsBackOf(manually_controlled_camera, header->type);
}

void FirstPersonGameDrawBackOf(svtx_frame *frame, void *ot, gool_object *obj) {
  ang rot;

  if (!DrawsBackOf(obj)) { return; }
  rot = obj->rot;
  obj->rot = FirstPersonTurnedRound(&rot);
  GfxTransformSvtx(frame, ot, obj);
  obj->rot = rot;
}

#define WUMPA_FRUIT_SPRITE 0 /* which of the wumpa code's sprites the fruit is */

static int Glows(gool_object *obj) {
  first_person_sprite sprite;
  gool_sprite_anim *fruit;

  fruit = StandInCodeSprite(obj->global, WUMPA_FRUIT_SPRITE);
  sprite.code = NSEIDToString(obj->global->eid);
  sprite.shows_fruit = &obj->anim_seq->s == fruit;
  sprite.status_b = obj->status_b;
  return FirstPersonGlows(FirstPersonCameraOn(), &sprite);
}

#define WUMPA_HALO_SIZES 2 /* how far the halo reaches, in the fruit's own size */
static const rgb8 WUMPA_HALO_COLOR = { 255, 150, 40 };

/* params is still where the sprite just drawn is */
void FirstPersonGameDrawGlow(gool_object *obj, void *ot) {
  int size;
  rgb8 color;

  if (!Glows(obj)) { return; }
  size = GoolSpriteSize(obj) * WUMPA_HALO_SIZES;
  color = HaloPulsedColor(WUMPA_HALO_COLOR, frames_elapsed);
  SwTransformHalo(ot, size, color, GoolSpriteFar(obj), GLGetPrimsTail(), &params);
}

int32_t FirstPersonGameControlYaw(gool_object *obj, int32_t camera_yaw) {
  return FirstPersonControlYaw(
    manually_controlled_camera,
    CoopPlayerIndex(obj),
    &look,
    camera_yaw);
}

void FirstPersonGameTweenCamera(int32_t alpha, tween_pose *drawn) {
  if (!manually_controlled_camera || !ThirdPersonIsOn(&game_settings)) { return; }
  drawn->trans = ThirdPersonTweenedCamera(&head_before, &head_now, &drawn->rot, alpha, &level_solid);
}
