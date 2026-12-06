/*
 * the first person view. see firstperson.h
 */
#include "firstperson.h"

vec FirstPersonEye(const vec *player_trans) {
  vec eye;

  eye = *player_trans;
  eye.y += FIRST_PERSON_EYE_HEIGHT;
  return eye;
}
