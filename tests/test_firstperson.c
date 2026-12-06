#include "utest.h"
#include "pc/firstperson.h"

UTEST(firstperson, the_eye_is_above_the_players_feet_at_his_head) {
  vec feet = { .x = 1000, .y = 2000, .z = 3000 };
  vec eye;

  eye = FirstPersonEye(&feet);
  ASSERT_EQ(1000, eye.x);
  ASSERT_EQ(2000 + FIRST_PERSON_EYE_HEIGHT, eye.y);
  ASSERT_EQ(3000, eye.z);
}
