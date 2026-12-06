/*
 * the first person view. see firstperson.h
 */
#include "firstperson.h"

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

first_person_look FirstPersonLookAlong(int32_t facing) {
  first_person_look look;

  look.yaw = angle12(facing - FIRST_PERSON_FACING_AHEAD);
  look.pitch = 0;
  return look;
}

void FirstPersonTurn(first_person_look *look, int32_t yaw_turn, int32_t pitch_turn) {
  look->yaw = angle12(look->yaw + yaw_turn);
  look->pitch = limit(look->pitch + pitch_turn, -FIRST_PERSON_PITCH_MAX, FIRST_PERSON_PITCH_MAX);
}

ang FirstPersonViewRot(const first_person_look *look) {
  ang rot;

  rot.x = look->yaw;
  rot.y = look->pitch;
  rot.z = 0;
  return rot;
}
