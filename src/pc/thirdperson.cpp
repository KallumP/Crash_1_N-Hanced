/*
 * the third person view. see thirdperson.h
 */
#include "thirdperson.h"

int ThirdPersonIsOn(int first_person_setting, int third_person_setting) {
  return third_person_setting && !first_person_setting;
}
