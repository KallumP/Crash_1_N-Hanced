/*
 * the first person view. see firstperson.h
 */
#include <string.h>
#include "firstperson.h"
#include "coop.h"
#include "levelahead.h"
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
  int through_eye,
  int levels_own_row,
  int32_t pitch,
  uint32_t screen_proj,
  int rows) {
  if (!through_eye) { return levels_own_row; }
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
  return through_eye && gool_type == GOOL_BOX_TYPE;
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

/* the yaw his pad's directions are from: up is the way he looks, where it was the way the game's camera does */
int32_t FirstPersonControlYaw(
  int through_eye,
  int player_idx,
  const first_person_look *look,
  int32_t camera_yaw) {
  if (FirstPersonEyeIsIn(through_eye, player_idx)) { return look->yaw; }
  return camera_yaw;
}
