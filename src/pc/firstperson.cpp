/*
 * the first person view. see firstperson.h
 */
#include <string.h>
#include "firstperson.h"
#include "coop.h"
#include "levelahead.h"
#include "standin_frame.h"
/* the game's, not pc/math.h, which "math.h" would find first. last, as <cmath>,
   which the headers above include, can't be read once sin and cos are its macros */
#include "../math.h"

/* a path the camera moves itself along (a cutscene's 1 and 3, the map's 7 and 8) shows what the game wants seen */
static int CameraMovesItself(int cam_mode) {
  return cam_mode == 1 || cam_mode == 3 || cam_mode == 7 || cam_mode == 8;
}

int FirstPersonApplies(const first_person_scene *scene) {
  return scene->setting_on && scene->in_level && !scene->in_demo
    && !scene->death_cam && !CameraMovesItself(scene->cam_mode);
}

vec FirstPersonEye(const vec *player_trans) {
  vec eye;

  eye = *player_trans;
  eye.y += FIRST_PERSON_EYE_HEIGHT;
  return eye;
}

/* the game's own camera is turned the way the level goes, which a player may spawn facing away from */
first_person_look FirstPersonFlatLookAlong(const ang *camera_rot) {
  first_person_look look;

  look.yaw = angle12(camera_rot->x);
  look.pitch = 0;
  return look;
}

void FirstPersonTurn(first_person_look *look, int32_t yaw_turn, int32_t pitch_turn) {
  int32_t pitch;

  pitch = look->pitch + pitch_turn;
  look->yaw = angle12(look->yaw + yaw_turn);
  look->pitch = limit(pitch, -FIRST_PERSON_PITCH_MAX, FIRST_PERSON_PITCH_MAX);
}

first_person_look FirstPersonShaken(
  const first_person_look *look,
  int spinning,
  uint32_t frame) {
  first_person_look shaken;
  int32_t turn;

  shaken = *look;
  if (!spinning) { return shaken; }
  turn = FIRST_PERSON_SPIN_SHAKE;
  if (frame % 2) { turn = -turn; }
  FirstPersonTurn(&shaken, turn, turn/2);
  return shaken;
}

ang FirstPersonViewRot(const first_person_look *look) {
  ang rot;

  rot.x = look->yaw;
  rot.y = look->pitch;
  rot.z = 0;
  return rot;
}

/* a replay's look is its recording's */
int FirstPersonPlayerTurnsLook(int applies, int game_paused, int replay_playing) {
  return applies && !game_paused && !replay_playing;
}

/* either way the player may now face away from where the look was */
int FirstPersonLookStartsAgain(int applied_before, int player_was_placed) {
  return !applied_before || player_was_placed;
}

/* a look never reaches straight up or down, so its pitch's cos is never 0 */
static int32_t HorizonRowsBelowMiddle(int32_t pitch, uint32_t screen_proj) {
  int64_t rise, run;

  rise = (int64_t)screen_proj * sin(pitch) * FIRST_PERSON_ROW_SCALE_NUM;
  run = (int64_t)cos(pitch) * FIRST_PERSON_ROW_SCALE_DEN;
  return (int32_t)(rise / run);
}

int FirstPersonHorizonRow(int32_t pitch, uint32_t screen_proj, int rows) {
  int32_t row;

  row = rows / 2 + HorizonRowsBelowMiddle(pitch, screen_proj);
  return limit(row, 0, rows);
}

int FirstPersonSkySplitRow(
  int manually_controlled_camera,
  int levels_own_row,
  int32_t pitch,
  uint32_t screen_proj,
  int rows) {
  if (!manually_controlled_camera) { return levels_own_row; }
  return FirstPersonHorizonRow(pitch, screen_proj, rows);
}

/* the whole angle units in moved pixels and what was carried; the rest is carried on */
static int32_t MouseTurn(int32_t moved, uint32_t sensitivity, int32_t *carried) {
  int32_t total;

  total = moved * (int32_t)sensitivity + *carried;
  *carried = total % FIRST_PERSON_MOUSE_SENSITIVITY;
  return total / FIRST_PERSON_MOUSE_SENSITIVITY;
}

/* the mouse moved right (x) and down (y): a camera turns right as its yaw falls */
void FirstPersonMouseLook(first_person_look *look, first_person_mouse *mouse,
  int32_t moved_x, int32_t moved_y, uint32_t sensitivity) {
  int32_t right, down;

  right = MouseTurn(moved_x, sensitivity, &mouse->carried_x);
  down = MouseTurn(moved_y, sensitivity, &mouse->carried_y);
  FirstPersonTurn(look, -right, -down);
}

static int32_t StickTravelPastRest(int32_t axis) {
  if (axis > FIRST_PERSON_STICK_REST) { return axis - FIRST_PERSON_STICK_REST; }
  if (axis < -FIRST_PERSON_STICK_REST) { return axis + FIRST_PERSON_STICK_REST; }
  return 0;
}

/* to the nearest angle unit */
static int32_t StickTurn(int32_t axis, uint32_t sensitivity) {
  int64_t turn, full, furthest;

  furthest = FIRST_PERSON_STICK_FULL - FIRST_PERSON_STICK_REST;
  turn = (int64_t)StickTravelPastRest(axis) * (int32_t)sensitivity * FIRST_PERSON_STICK_TURN;
  full = furthest * FIRST_PERSON_STICK_SENSITIVITY;
  if (turn < 0) { return (int32_t)((turn - full / 2) / full); }
  return (int32_t)((turn + full / 2) / full);
}

/* a stick's x runs left to right and its y up to down, as the mouse's */
void FirstPersonStickLook(
  first_person_look *look,
  int32_t stick_x,
  int32_t stick_y,
  uint32_t sensitivity) {
  int32_t right, down;

  right = StickTurn(stick_x, sensitivity);
  down = StickTurn(stick_y, sensitivity);
  FirstPersonTurn(look, -right, -down);
}

int FirstPersonDrawsBackOf(int manually_controlled_camera, int gool_type) {
  return manually_controlled_camera && gool_type == GOOL_BOX_TYPE;
}

int FirstPersonDrawsBackOfPillar(
  int manually_controlled_camera,
  lid_t lid,
  const char *code) {
  if (!manually_controlled_camera || !LevelAheadIsBoulderLevel(lid)) { return 0; }
  return !strcmp(code, FIRST_PERSON_PILLAR_CODE);
}

static int IsWumpaFruit(const first_person_sprite *sprite) {
  return sprite->shows_fruit && !strcmp(sprite->code, GOOL_PICKUP_CODE);
}

int FirstPersonGlows(int first_person_camera, const first_person_sprite *sprite) {
  if (!first_person_camera || !IsWumpaFruit(sprite)) { return 0; }
  return !GoolIsOnScreenPlane(sprite->status_b);
}

ang FirstPersonTurnedRound(const ang *rot) {
  ang turned;

  turned = *rot;
  turned.x = angle12(rot->x + 0x800);
  return turned;
}

int FirstPersonCameraFollows(int manually_controlled_camera, int player_idx) {
  return manually_controlled_camera && player_idx == COOP_PLAYER_ONE;
}

/* the eye is in his head, so his own model would only get in its way */
int FirstPersonHidesPlayer(int first_person_camera, int player_idx, int model_has_hog) {
  return FirstPersonCameraFollows(first_person_camera, player_idx) && !model_has_hog;
}

int FirstPersonShowsSnout(int setting_on, int model_is_crash) {
  return setting_on && model_is_crash;
}

int FirstPersonPolygonIsOfSnout(const svtx_frame *standing, const tgeo_polygon *polygon) {
  int32_t at[3];
  int corner;

  for (corner=0;corner<3;corner++) {
    StandInAbsolute(standing, StandInCorner(polygon, corner), at);
    if (at[2] >= FIRST_PERSON_SNOUT_FROM) { return 1; }
  }
  return 0;
}

static int32_t SnoutTipHeight(const svtx_frame *frame) {
  int32_t at[3];

  StandInAbsolute(frame, FIRST_PERSON_SNOUT_TIP, at);
  return at[1];
}

static int32_t HighestSnoutTipHeight(svtx_frame *const *frames, int frame_count) {
  int32_t highest, height;
  int i;

  highest = SnoutTipHeight(frames[0]);
  for (i = 1; i < frame_count; i++) {
    height = SnoutTipHeight(frames[i]);
    highest = max(highest, height);
  }
  return highest;
}

int32_t FirstPersonSnoutDip(svtx_frame *const *frames, int frame_count, int shown) {
  int32_t below, dip;

  below = HighestSnoutTipHeight(frames, frame_count) - SnoutTipHeight(frames[shown]);
  dip = below * FIRST_PERSON_MODEL_UNIT * FIRST_PERSON_DIP_PERCENT / 100;
  return min(dip, FIRST_PERSON_DIP_MAX);
}

/*
 * from his model's origin to the eye in his face, as the model stands
 * when the view looks level along yaw 0
 */
static vec OriginToFace(void) {
  vec face;

  face.x = -FIRST_PERSON_FACE_ACROSS * FIRST_PERSON_MODEL_UNIT;
  face.y = FIRST_PERSON_FACE_UP * FIRST_PERSON_MODEL_UNIT;
  face.z = -FIRST_PERSON_FACE_FORWARD * FIRST_PERSON_MODEL_UNIT;
  return face;
}

vec FirstPersonTurnedWithView(const vec *v, const ang *view_rotation) {
  vec turned;
  int64_t sx, cx, sy, cy, tilted_z;

  sx = msin(view_rotation->x);
  cx = mcos(view_rotation->x);
  sy = msin(view_rotation->y);
  cy = mcos(view_rotation->y);
  tilted_z = (sy*v->y + cy*v->z) >> 12;
  turned.x = (int32_t)((cx*v->x + sx*tilted_z) >> 12);
  turned.y = (int32_t)((cy*v->y - sy*v->z) >> 12);
  turned.z = (int32_t)((cx*tilted_z - sx*v->x) >> 12);
  return turned;
}

/*
 * an object is turned by its rot's x less its z, tilted by its y, then
 * turned by its z: so he faces away first
 */
static ang FacingWithView(const ang *view_rotation) {
  ang rotation;

  rotation = FirstPersonTurnedRound(view_rotation);
  rotation.z = view_rotation->x;
  return rotation;
}

tween_pose FirstPersonSnoutModelPose(const vec *eye, const ang *view_rotation) {
  tween_pose model;
  vec level_face, face;

  level_face = OriginToFace();
  face = FirstPersonTurnedWithView(&level_face, view_rotation);
  model.trans.x = eye->x - face.x;
  model.trans.y = eye->y - face.y;
  model.trans.z = eye->z - face.z;
  model.rot = FacingWithView(view_rotation);
  model.scale.x = FIRST_PERSON_MODEL_SCALE;
  model.scale.y = FIRST_PERSON_MODEL_SCALE;
  model.scale.z = FIRST_PERSON_MODEL_SCALE * FIRST_PERSON_SNOUT_STRETCH_PERCENT / 100;
  return model;
}

/* the yaw his pad's directions are from: up is the way he looks, where it was the way the game's camera does */
int32_t FirstPersonControlYaw(
  int manually_controlled_camera,
  int player_idx,
  const first_person_look *look,
  int32_t camera_yaw) {
  if (FirstPersonCameraFollows(manually_controlled_camera, player_idx)) {
    return look->yaw;
  }
  return camera_yaw;
}
