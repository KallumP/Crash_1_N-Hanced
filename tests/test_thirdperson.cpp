#include "utest.h"
#include "pc/thirdperson.h"

static pc_settings SettingsWith(int first_person, int third_person) {
  pc_settings settings;

  SettingsReset(&settings);
  settings.first_person = first_person;
  settings.third_person = third_person;
  return settings;
}

static const pc_settings third_person_on = SettingsWith(0, 1);
static const pc_settings both_on = SettingsWith(1, 1);
static const pc_settings both_off = SettingsWith(0, 0);

UTEST(thirdperson, is_on_with_its_setting_on_and_first_person_off) {
  ASSERT_TRUE(ThirdPersonIsOn(&third_person_on));
}

UTEST(thirdperson, is_off_with_first_person_on) {
  ASSERT_FALSE(ThirdPersonIsOn(&both_on));
}

UTEST(thirdperson, is_off_with_its_setting_off) {
  ASSERT_FALSE(ThirdPersonIsOn(&both_off));
}

static const pc_settings first_person_on = SettingsWith(1, 0);

UTEST(thirdperson, the_look_is_on_with_third_person_on) {
  ASSERT_TRUE(ThirdPersonOrFirstPersonIsOn(&third_person_on));
}

UTEST(thirdperson, the_look_is_on_with_first_person_on) {
  ASSERT_TRUE(ThirdPersonOrFirstPersonIsOn(&first_person_on));
}

UTEST(thirdperson, the_look_is_off_with_both_off) {
  ASSERT_FALSE(ThirdPersonOrFirstPersonIsOn(&both_off));
}

#define VIEW_IS_CAMERA     1
#define GAMES_OWN_CAMERA   0

UTEST(thirdperson, in_first_person_the_view_is_in_his_head) {
  ASSERT_TRUE(ThirdPersonViewIsInHisHead(VIEW_IS_CAMERA, &first_person_on));
}

UTEST(thirdperson, in_third_person_the_view_isnt_in_his_head) {
  ASSERT_FALSE(ThirdPersonViewIsInHisHead(VIEW_IS_CAMERA, &third_person_on));
}

UTEST(thirdperson, with_the_games_own_camera_the_view_isnt_in_his_head) {
  ASSERT_FALSE(ThirdPersonViewIsInHisHead(GAMES_OWN_CAMERA, &first_person_on));
}

static const ang level_camera = { .y = 0, .x = 0x300, .z = 0 };

UTEST(thirdperson, a_third_person_look_starts_tipped_down_at_him) {
  first_person_look look;

  look = ThirdPersonStartingLook(&third_person_on, &level_camera);
  ASSERT_EQ(THIRD_PERSON_START_PITCH, look.pitch);
}

UTEST(thirdperson, a_first_person_look_starts_level) {
  first_person_look look;

  look = ThirdPersonStartingLook(&first_person_on, &level_camera);
  ASSERT_EQ(0, look.pitch);
}

UTEST(thirdperson, a_starting_look_is_turned_the_way_the_games_camera_is) {
  first_person_look look;

  look = ThirdPersonStartingLook(&third_person_on, &level_camera);
  ASSERT_EQ(0x300, look.yaw);
}

UTEST(thirdperson, in_third_person_a_look_is_kept_short_of_straight_up) {
  first_person_look look = { .yaw = 0, .pitch = FIRST_PERSON_PITCH_MAX };

  ThirdPersonKeepLookInRange(&look, &third_person_on);
  ASSERT_LT(look.pitch, FIRST_PERSON_PITCH_MAX);
}

UTEST(thirdperson, in_first_person_a_look_can_go_up_to_first_persons_limit) {
  first_person_look look = { .yaw = 0, .pitch = FIRST_PERSON_PITCH_MAX };

  ThirdPersonKeepLookInRange(&look, &first_person_on);
  ASSERT_EQ(FIRST_PERSON_PITCH_MAX, look.pitch);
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

UTEST(thirdperson, a_look_starts_the_way_the_games_camera_is_turned) {
  ang camera_rot = { .y = -0x90, .x = 0x1200, .z = 0x10 };
  first_person_look look;

  look = ThirdPersonLookAlong(&camera_rot);
  ASSERT_EQ(0x200, look.yaw);
}

UTEST(thirdperson, a_look_starts_tipped_down_at_him) {
  ang camera_rot = { .y = 0, .x = 0, .z = 0 };
  first_person_look look;

  look = ThirdPersonLookAlong(&camera_rot);
  ASSERT_EQ(THIRD_PERSON_START_PITCH, look.pitch);
}

UTEST(thirdperson, a_look_stops_short_of_looking_straight_down) {
  first_person_look look = { .yaw = 0x100, .pitch = -FIRST_PERSON_PITCH_MAX };

  ThirdPersonKeepPitch(&look);
  ASSERT_EQ(-THIRD_PERSON_PITCH_DOWN, look.pitch);
}

UTEST(thirdperson, a_look_stops_short_of_swinging_the_camera_into_the_floor) {
  first_person_look look = { .yaw = 0x100, .pitch = FIRST_PERSON_PITCH_MAX };

  ThirdPersonKeepPitch(&look);
  ASSERT_EQ(THIRD_PERSON_PITCH_UP, look.pitch);
}

UTEST(thirdperson, a_look_between_the_stops_is_kept) {
  first_person_look look = { .yaw = 0x100, .pitch = -0x40 };

  ThirdPersonKeepPitch(&look);
  ASSERT_EQ(-0x40, look.pitch);
}
