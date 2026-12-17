#include "utest.h"
#include "pc/thirdperson.h"

#define OFF 0
#define ON  1

UTEST(thirdperson, is_on_with_its_setting_on_and_first_person_off) {
  ASSERT_TRUE(ThirdPersonIsOn(OFF, ON));
}

UTEST(thirdperson, is_off_with_first_person_on) {
  ASSERT_FALSE(ThirdPersonIsOn(ON, ON));
}

UTEST(thirdperson, is_off_with_its_setting_off) {
  ASSERT_FALSE(ThirdPersonIsOn(OFF, OFF));
}

static const vec feet = { .x = 1000, .y = 2000, .z = 3000 };

UTEST(thirdperson, looking_level_along_yaw_0_the_camera_is_straight_behind_his_head) {
  first_person_look look = { .yaw = 0, .pitch = 0 };
  vec camera;

  camera = ThirdPersonCamera(&feet, &look);
  ASSERT_EQ(1000, camera.x);
  ASSERT_EQ(2000 + FIRST_PERSON_EYE_HEIGHT, camera.y);
  ASSERT_EQ(3000 + THIRD_PERSON_DISTANCE, camera.z);
}

UTEST(thirdperson, turned_a_quarter_round_the_camera_swings_round_his_head) {
  first_person_look look = { .yaw = 0x400, .pitch = 0 };
  vec camera;

  camera = ThirdPersonCamera(&feet, &look);
  ASSERT_EQ(1000 + THIRD_PERSON_DISTANCE, camera.x);
  ASSERT_EQ(3000, camera.z);
}

UTEST(thirdperson, looking_down_the_camera_rises_above_his_head) {
  first_person_look look = { .yaw = 0, .pitch = -0x400 / 3 };
  vec camera;

  camera = ThirdPersonCamera(&feet, &look);
  ASSERT_GT(camera.y, 2000 + FIRST_PERSON_EYE_HEIGHT);
}
