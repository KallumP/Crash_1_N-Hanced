/*
 * first person in the game: the look, kept each game frame. see firstperson.h
 */
#include <SDL2/SDL.h>
#include "firstperson.h"
#include "coop.h"
#include "tween.h"
#include "gamepad.h"
#include "pad.h"
#include "settings.h"
#include "globals.h"
#include "gool.h"
#include "level.h"
#include "ns.h"

extern ns_struct ns;
extern zone_path *cur_path;
extern gool_object *crash;
extern int paused;

static first_person_look look;
static first_person_mouse mouse;
static int applies; /* this game frame */
static int mouse_captured;
static vec last_trans; /* player one's, the game frame before */
static int eye_is_camera;

/* what the eye took the place of */
static struct {
  cam_state cam;
  uint32_t screen_proj;
} games_own;

static int FirstPersonGameApplies(void) {
  first_person_scene scene;

  if (!crash || !cur_path) { return 0; }
  scene.setting_on = game_settings.first_person;
  scene.in_level = CoopLevelShowsOutfits(ns.ldat->lid);
  scene.cam_mode = cur_path->cam_mode;
  scene.death_cam = (cur_display_flags & GOOL_FLAG_SPIN_DEATH) != 0;
  scene.in_demo = pbak_state != 0;
  return FirstPersonApplies(&scene);
}

/* captured, the mouse has no pointer and reports only how far it moved */
static void CaptureMouse(int capture) {
  if (capture == mouse_captured) { return; }
  SDL_SetRelativeMouseMode(capture);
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

static void LookAround(void) {
  LookWithMouse();
  LookWithStick();
}

/* put somewhere (a spawn, a checkpoint, a warp), not walked there */
static int PlayerWasPlaced(void) {
  return TweenJumpedFurther(&last_trans, &crash->trans, TWEEN_JUMP);
}

static void LookThroughEye(void) {
  games_own.cam = cam;
  games_own.screen_proj = GfxGetScreenProj();
  cam.trans = FirstPersonEye(&crash->trans);
  cam.rot = FirstPersonViewRot(&look);
  GfxSetScreenProj(FIRST_PERSON_SCREEN_PROJ);
  eye_is_camera = 1;
}

/* once a game frame, after the camera's own update */
void FirstPersonGameUpdate(void) {
  int applied;

  applied = applies;
  applies = FirstPersonGameApplies();
  CaptureMouse(applies && !paused);
  if (!applies) { return; }
  if (!applied || PlayerWasPlaced())
    look = FirstPersonLookAsCamera(&cam.rot);
  if (!paused) { LookAround(); }
  last_trans = crash->trans;
  LookThroughEye();
}

/* once a game frame, when it and the frames between it and the next are drawn */
void FirstPersonGameGiveCameraBack(void) {
  if (!eye_is_camera) { return; }
  cam = games_own.cam;
  GfxSetScreenProj(games_own.screen_proj);
  eye_is_camera = 0;
}

const cam_state *FirstPersonGamesOwnCamera(void) {
  if (eye_is_camera) { return &games_own.cam; }
  return &cam;
}

int FirstPersonGameHidesObject(gool_object *obj) {
  return FirstPersonHidesPlayer(eye_is_camera, CoopPlayerIndex(obj));
}

int32_t FirstPersonGameControlYaw(gool_object *obj, int32_t camera_yaw) {
  return FirstPersonControlYaw(eye_is_camera, CoopPlayerIndex(obj), &look, camera_yaw);
}
