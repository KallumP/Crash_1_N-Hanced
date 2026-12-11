/*
 * the first person view. see firstperson.h
 */
#include <string.h>
#include "firstperson.h"
#include "coop.h"
#include "levelahead.h"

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
first_person_look FirstPersonLevelLookAlong(const ang *camera_rot) {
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

static int32_t StickPushedPastRest(int32_t axis) {
  if (axis > FIRST_PERSON_STICK_REST) { return axis - FIRST_PERSON_STICK_REST; }
  if (axis < -FIRST_PERSON_STICK_REST) { return axis + FIRST_PERSON_STICK_REST; }
  return 0;
}

/* to the nearest angle unit */
static int32_t StickTurn(int32_t axis, uint32_t sensitivity) {
  int64_t turn, full, furthest;

  furthest = FIRST_PERSON_STICK_FULL - FIRST_PERSON_STICK_REST;
  turn = (int64_t)StickPushedPastRest(axis) * (int32_t)sensitivity * FIRST_PERSON_STICK_TURN;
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

int FirstPersonDrawsBackOf(int through_eye, int gool_type) {
  return through_eye && gool_type == FIRST_PERSON_CRATE_TYPE;
}

int FirstPersonDrawsBackOfPillar(int through_eye, lid_t lid, const char *code) {
  if (!through_eye || !LevelAheadIsBoulderLevel(lid)) { return 0; }
  return !strcmp(code, FIRST_PERSON_PILLAR_CODE);
}

static int IsWumpaFruit(const first_person_sprite *sprite) {
  return sprite->shows_fruit && !strcmp(sprite->code, FIRST_PERSON_WUMPA_CODE);
}

int FirstPersonGlows(int through_eye, const first_person_sprite *sprite) {
  if (!through_eye || !IsWumpaFruit(sprite)) { return 0; }
  return !GoolIsOnScreenPlane(sprite->status_b);
}

ang FirstPersonTurnedRound(const ang *rot) {
  ang turned;

  turned = *rot;
  turned.x = angle12(rot->x + 0x800);
  return turned;
}

int FirstPersonEyeIsIn(int through_eye, int player_idx) {
  return through_eye && player_idx == COOP_PLAYER_ONE;
}

/* the eye is in his head, so his own model would only get in its way */
int FirstPersonHidesPlayer(int through_eye, int player_idx, int model_has_hog) {
  return FirstPersonEyeIsIn(through_eye, player_idx) && !model_has_hog;
}

/* from his model's origin to the eye in his face, as the model stands when the view looks level along yaw 0 */
static vec OriginToFace(void) {
  vec face;

  face.x = -FIRST_PERSON_FACE_ACROSS * FIRST_PERSON_MODEL_UNIT;
  face.y = FIRST_PERSON_FACE_UP * FIRST_PERSON_MODEL_UNIT;
  face.z = -FIRST_PERSON_FACE_FORWARD * FIRST_PERSON_MODEL_UNIT;
  return face;
}

tween_pose FirstPersonNoseModelPose(const vec *eye, const ang *view_rot) {
  tween_pose model;
  vec face;

  face = OriginToFace();
  model.trans.x = eye->x - face.x;
  model.trans.y = eye->y - face.y;
  model.trans.z = eye->z - face.z;
  model.rot = *view_rot;
  model.scale.x = FIRST_PERSON_MODEL_SCALE;
  model.scale.y = FIRST_PERSON_MODEL_SCALE;
  model.scale.z = FIRST_PERSON_MODEL_SCALE;
  return model;
}

/* the yaw his pad's directions are from: up is the way he looks, where it was the way the game's camera does */
int32_t FirstPersonControlYaw(
  int through_eye,
  int player_idx,
  const first_person_look *look,
  int32_t camera_yaw) {
  if (FirstPersonEyeIsIn(through_eye, player_idx)) { return look->yaw; }
  return camera_yaw;
}
