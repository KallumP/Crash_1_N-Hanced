/*
 * the third person view. see thirdperson.h
 */
#include "thirdperson.h"

int ThirdPersonIsOn(const pc_settings *settings) {
  return settings->third_person && !settings->first_person;
}

/* the way the look goes is -z, looking level along yaw 0 */
static vec HeadToCamera(const first_person_look *look) {
  vec level_behind;
  ang view_rotation;

  level_behind.x = 0;
  level_behind.y = 0;
  level_behind.z = THIRD_PERSON_DISTANCE;
  view_rotation = FirstPersonViewRot(look);
  return FirstPersonTurnedWithView(&level_behind, &view_rotation);
}

vec ThirdPersonCamera(const vec *player_trans, const first_person_look *look) {
  vec head, behind, camera;

  head = FirstPersonEye(player_trans);
  behind = HeadToCamera(look);
  camera.x = head.x + behind.x;
  camera.y = head.y + behind.y;
  camera.z = head.z + behind.z;
  return camera;
}

first_person_look ThirdPersonLookAlong(const ang *camera_rot) {
  first_person_look look;

  look = FirstPersonFlatLookAlong(camera_rot);
  look.pitch = THIRD_PERSON_START_PITCH;
  return look;
}

void ThirdPersonKeepPitch(first_person_look *look) {
  look->pitch = limit(look->pitch, -THIRD_PERSON_PITCH_DOWN, THIRD_PERSON_PITCH_UP);
}

int ThirdPersonOrFirstPersonIsOn(const pc_settings *settings) {
  return 0;
}

int ThirdPersonViewIsInHisHead(int view_is_camera, const pc_settings *settings) {
  return 0;
}

first_person_look ThirdPersonStartingLook(const pc_settings *settings, const ang *camera_rot) {
  first_person_look look = { 0, 0 };

  return look;
}

void ThirdPersonKeepLookInRange(first_person_look *look, const pc_settings *settings) {
}
