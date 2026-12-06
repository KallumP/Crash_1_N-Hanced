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

UTEST(firstperson, a_look_starts_level_the_way_the_player_faces) {
  first_person_look look;

  look = FirstPersonLookAlong(0xA00);
  ASSERT_EQ(0x200, look.yaw);
  ASSERT_EQ(0, look.pitch);
}

UTEST(firstperson, turning_adds_to_the_look) {
  first_person_look look = { .yaw = 0x100, .pitch = 0x40 };

  FirstPersonTurn(&look, 0x80, -0x60);
  ASSERT_EQ(0x180, look.yaw);
  ASSERT_EQ(-0x20, look.pitch);
}

UTEST(firstperson, a_turn_past_a_full_circle_comes_back_round) {
  first_person_look look = { .yaw = 0xF80, .pitch = 0 };

  FirstPersonTurn(&look, 0x100, 0);
  ASSERT_EQ(0x080, look.yaw);
}

UTEST(firstperson, a_look_stops_short_of_straight_up) {
  first_person_look look = { .yaw = 0, .pitch = FIRST_PERSON_PITCH_MAX - 0x10 };

  FirstPersonTurn(&look, 0, 0x200);
  ASSERT_EQ(FIRST_PERSON_PITCH_MAX, look.pitch);
}

UTEST(firstperson, a_look_stops_short_of_straight_down) {
  first_person_look look = { .yaw = 0, .pitch = -FIRST_PERSON_PITCH_MAX + 0x10 };

  FirstPersonTurn(&look, 0, -0x200);
  ASSERT_EQ(-FIRST_PERSON_PITCH_MAX, look.pitch);
}

UTEST(firstperson, the_view_turns_and_tilts_with_the_look_and_never_rolls) {
  first_person_look look = { .yaw = 0x300, .pitch = -0x80 };
  ang rot;

  rot = FirstPersonViewRot(&look);
  ASSERT_EQ(0x300, rot.x);
  ASSERT_EQ(-0x80, rot.y);
  ASSERT_EQ(0, rot.z);
}
