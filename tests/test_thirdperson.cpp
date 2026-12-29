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

#define MANUAL_CAMERA    1
#define GAMES_OWN_CAMERA 0

UTEST(thirdperson, in_first_person_its_the_first_person_camera) {
  ASSERT_TRUE(ThirdPersonFirstPersonCameraOn(MANUAL_CAMERA, &first_person_on));
}

UTEST(thirdperson, in_third_person_its_not_the_first_person_camera) {
  ASSERT_FALSE(ThirdPersonFirstPersonCameraOn(MANUAL_CAMERA, &third_person_on));
}

UTEST(thirdperson, with_the_games_own_camera_its_not_the_first_person_camera) {
  ASSERT_FALSE(ThirdPersonFirstPersonCameraOn(GAMES_OWN_CAMERA, &first_person_on));
}

static const ang level_camera = { .y = 0, .x = 0x300, .z = 0 };

UTEST(thirdperson, a_third_person_look_starts_tipped_down_at_him) {
  first_person_look look;

  look = ThirdPersonStartingLook(&third_person_on, &level_camera);
  ASSERT_LT(look.pitch, 0);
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

static const vec head = { .x = 1000, .y = 2000, .z = 3000 };

static vec CameraLooking(int32_t yaw, int32_t pitch) {
  first_person_look look = { .yaw = yaw, .pitch = pitch };
  ang view_rotation;

  view_rotation = FirstPersonViewRot(&look);
  return ThirdPersonCameraBehindHead(&head, &view_rotation);
}

UTEST(thirdperson, looking_level_along_yaw_0_the_camera_is_its_distance_straight_behind_his_head) {
  vec camera;

  camera = CameraLooking(0, 0);
  ASSERT_EQ(head.x, camera.x);
  ASSERT_EQ(head.y, camera.y);
  ASSERT_EQ(head.z + THIRD_PERSON_DISTANCE, camera.z);
}

UTEST(thirdperson, quarter_turn_round_the_camera_swings_a_quarter_round_his_head) {
  vec camera;

  camera = CameraLooking(0x400, 0);
  ASSERT_EQ(head.x + THIRD_PERSON_DISTANCE, camera.x);
  ASSERT_EQ(head.z, camera.z);
}

UTEST(thirdperson, turned_half_round_the_camera_is_on_the_other_side_of_his_head) {
  vec camera;

  camera = CameraLooking(0x800, 0);
  ASSERT_EQ(head.x, camera.x);
  ASSERT_EQ(head.z - THIRD_PERSON_DISTANCE, camera.z);
}

#define HALF_WAY_DOWN -0x200 /* 45 degrees */

UTEST(thirdperson, looking_half_way_down_the_camera_rises_as_far_as_it_is_back) {
  vec camera;

  camera = CameraLooking(0, HALF_WAY_DOWN);
  ASSERT_GT(camera.y, head.y);
  ASSERT_EQ(camera.z - head.z, camera.y - head.y);
}

UTEST(thirdperson, a_look_one_past_the_lowest_pitch_stops_at_it) {
  first_person_look look = { .yaw = 0, .pitch = THIRD_PERSON_PITCH_LOWEST - 1 };

  ThirdPersonLimitPitch(&look);
  ASSERT_EQ(THIRD_PERSON_PITCH_LOWEST, look.pitch);
}

UTEST(thirdperson, a_look_at_the_lowest_pitch_is_kept) {
  first_person_look look = { .yaw = 0, .pitch = THIRD_PERSON_PITCH_LOWEST };

  ThirdPersonLimitPitch(&look);
  ASSERT_EQ(THIRD_PERSON_PITCH_LOWEST, look.pitch);
}

UTEST(thirdperson, a_look_one_past_the_highest_pitch_stops_at_it) {
  first_person_look look = { .yaw = 0, .pitch = THIRD_PERSON_PITCH_HIGHEST + 1 };

  ThirdPersonLimitPitch(&look);
  ASSERT_EQ(THIRD_PERSON_PITCH_HIGHEST, look.pitch);
}

UTEST(thirdperson, a_look_at_the_highest_pitch_is_kept) {
  first_person_look look = { .yaw = 0, .pitch = THIRD_PERSON_PITCH_HIGHEST };

  ThirdPersonLimitPitch(&look);
  ASSERT_EQ(THIRD_PERSON_PITCH_HIGHEST, look.pitch);
}

#define SIXTY_DEGREES_UP 0x2AA

UTEST(thirdperson, a_look_can_tilt_60_degrees_up) {
  first_person_look look = { .yaw = 0, .pitch = SIXTY_DEGREES_UP };

  ThirdPersonLimitPitch(&look);
  ASSERT_EQ(SIXTY_DEGREES_UP, look.pitch);
}

UTEST(thirdperson, the_lowest_pitch_stops_short_of_first_persons) {
  ASSERT_GT(THIRD_PERSON_PITCH_LOWEST, -FIRST_PERSON_PITCH_MAX);
}

static const vec last_frame = { .x = 900, .y = 2000, .z = 3500 };
static const vec this_frame = { .x = 1000, .y = 2050, .z = 3000 };

#define CARRIED_ON    0
#define STARTED_AGAIN 1

UTEST(thirdperson, the_camera_leads_him_by_his_last_move) {
  vec lead;

  lead = ThirdPersonLeadPosition(&this_frame, &last_frame, CARRIED_ON);
  ASSERT_EQ(1100, lead.x);
  ASSERT_EQ(2100, lead.y);
  ASSERT_EQ(2500, lead.z);
}

UTEST(thirdperson, started_again_the_camera_doesnt_lead_him) {
  vec lead;

  lead = ThirdPersonLeadPosition(&this_frame, &last_frame, STARTED_AGAIN);
  ASSERT_EQ(this_frame.x, lead.x);
  ASSERT_EQ(this_frame.y, lead.y);
  ASSERT_EQ(this_frame.z, lead.z);
}

static const vec head_before = { .x = 1000, .y = 2000, .z = 3000 };
static const vec head_now = { .x = 1000, .y = 2000, .z = 5000 };
static const vec far_head = { .x = 1000, .y = 2000, .z = 3000 + TWEEN_JUMP + 1 };
static const ang quarter_turn = { .y = 0, .x = 0x400, .z = 0 };

#define HALF_WAY (TWEEN_ONE / 2)

static int SolidFrom(const vec *point, void *wall_z) {
  return point->z >= *(int32_t*)wall_z;
}

static int NothingSolid(const vec *point, void *context) {
  return 0;
}

static const third_person_solid open_air = { NothingSolid, nullptr };

UTEST(thirdperson, between_game_frames_a_turning_camera_stays_its_distance_from_his_head) {
  vec camera;

  camera = ThirdPersonTweenedCamera(&head_before, &head_before, &quarter_turn, HALF_WAY, &open_air);
  ASSERT_EQ(head_before.x + THIRD_PERSON_DISTANCE, camera.x);
}

UTEST(thirdperson, between_game_frames_the_camera_follows_his_head_part_way) {
  vec camera;

  camera = ThirdPersonTweenedCamera(&head_before, &head_now, &quarter_turn, HALF_WAY, &open_air);
  ASSERT_EQ(4000, camera.z);
}

UTEST(thirdperson, between_game_frames_a_head_put_far_off_isnt_followed_part_way) {
  vec camera;

  camera = ThirdPersonTweenedCamera(&head_before, &far_head, &quarter_turn, HALF_WAY, &open_air);
  ASSERT_EQ(far_head.z, camera.z);
}

static uint16_t Leaf(int type, int subtype) {
  return (uint16_t)((subtype << 3) | type);
}

UTEST(thirdperson, plain_ground_is_solid) {
  ASSERT_TRUE(ThirdPersonLeafIsSolid(Leaf(0, 0)));
}

UTEST(thirdperson, a_floor_is_solid) {
  ASSERT_TRUE(ThirdPersonLeafIsSolid(Leaf(1, 0)));
}

UTEST(thirdperson, a_floor_with_an_event_subtype_is_solid) {
  ASSERT_TRUE(ThirdPersonLeafIsSolid(Leaf(1, 11)));
}

UTEST(thirdperson, a_type_2_leaf_is_solid) {
  ASSERT_TRUE(ThirdPersonLeafIsSolid(Leaf(2, 0)));
}

UTEST(thirdperson, an_event_type_3_leaf_isnt_solid) {
  ASSERT_FALSE(ThirdPersonLeafIsSolid(Leaf(3, 0)));
}

UTEST(thirdperson, an_event_type_4_leaf_isnt_solid) {
  ASSERT_FALSE(ThirdPersonLeafIsSolid(Leaf(4, 0)));
}

UTEST(thirdperson, ground_of_subtype_1_isnt_solid) {
  ASSERT_FALSE(ThirdPersonLeafIsSolid(Leaf(0, 1)));
}

UTEST(thirdperson, ground_of_subtype_38_isnt_solid) {
  ASSERT_FALSE(ThirdPersonLeafIsSolid(Leaf(0, 38)));
}

UTEST(thirdperson, ground_of_subtype_39_is_solid) {
  ASSERT_TRUE(ThirdPersonLeafIsSolid(Leaf(0, 39)));
}

UTEST(thirdperson, ground_of_the_highest_subtype_is_solid) {
  ASSERT_TRUE(ThirdPersonLeafIsSolid(Leaf(0, 63)));
}

#define BOX (THIRD_PERSON_DISTANCE * 2 / 7)

static const vec head_at_zero = { .x = 0, .y = 0, .z = 0 };
static const vec wanted_behind = { .x = 0, .y = 0, .z = THIRD_PERSON_DISTANCE };
static const vec wanted_up_behind = { .x = 0, .y = THIRD_PERSON_DISTANCE, .z = THIRD_PERSON_DISTANCE };

static vec CameraWithWallAt(int32_t wall_z, const vec *wanted) {
  third_person_solid walled;

  walled.solid_at = SolidFrom;
  walled.context = &wall_z;
  return ThirdPersonCameraClearOfSolid(&head_at_zero, wanted, &walled);
}

UTEST(thirdperson, with_nothing_solid_the_camera_goes_all_the_way_out) {
  vec camera;

  camera = ThirdPersonCameraClearOfSolid(&head_at_zero, &wanted_behind, &open_air);
  ASSERT_EQ(THIRD_PERSON_DISTANCE, camera.z);
}

/* between two of the camera's steps */
#define WALL_Z (2 * BOX + BOX / 8)

UTEST(thirdperson, the_camera_stops_more_than_a_quarter_box_short_of_a_wall) {
  vec camera;

  camera = CameraWithWallAt(WALL_Z, &wanted_behind);
  ASSERT_LT(camera.z, WALL_Z - BOX / 4);
}

UTEST(thirdperson, the_camera_stops_within_half_a_box_of_a_wall) {
  vec camera;

  camera = CameraWithWallAt(WALL_Z, &wanted_behind);
  ASSERT_GE(camera.z, WALL_Z - BOX / 2);
}

UTEST(thirdperson, a_wall_where_the_camera_would_be_stops_it) {
  vec camera;

  camera = CameraWithWallAt(THIRD_PERSON_DISTANCE, &wanted_behind);
  ASSERT_LT(camera.z, THIRD_PERSON_DISTANCE);
}

UTEST(thirdperson, a_wall_nearer_than_the_gap_brings_the_camera_to_his_head) {
  vec camera;

  camera = CameraWithWallAt(BOX / 8, &wanted_behind);
  ASSERT_EQ(0, camera.z);
}

UTEST(thirdperson, a_camera_stopped_short_stays_on_the_line_out_from_his_head) {
  vec camera;

  camera = CameraWithWallAt(2 * BOX, &wanted_up_behind);
  ASSERT_EQ(camera.z, camera.y);
}

static const ang no_turn = { .y = 0, .x = 0, .z = 0 };

UTEST(thirdperson, between_game_frames_the_camera_stops_short_of_a_wall) {
  third_person_solid walled;
  int32_t wall_z;
  vec camera;

  wall_z = 2 * BOX;
  walled.solid_at = SolidFrom;
  walled.context = &wall_z;
  camera = ThirdPersonTweenedCamera(&head_at_zero, &head_at_zero, &no_turn, HALF_WAY, &walled);
  ASSERT_LE(camera.z, wall_z - BOX / 4);
}

/* a box-wide crate 2 boxes along z */
static const bound crate = { .p1 = { .x = -BOX / 2, .y = -BOX / 2, .z = 2 * BOX - BOX / 2 },
                             .p2 = { .x = BOX / 2, .y = BOX / 2, .z = 2 * BOX + BOX / 2 } };
static const vec along_z_near = { .x = 0, .y = 0, .z = 0 };
static const vec along_z_far = { .x = 0, .y = 0, .z = 4 * BOX };

static vec At(int32_t x, int32_t y, int32_t z) {
  vec v;

  v.x = x;
  v.y = y;
  v.z = z;
  return v;
}

UTEST(thirdperson, a_bound_on_the_line_crosses_it) {
  ASSERT_TRUE(ThirdPersonBoundCrossesLine(&crate, &along_z_near, &along_z_far));
}

UTEST(thirdperson, a_bound_on_the_line_crosses_it_either_way) {
  ASSERT_TRUE(ThirdPersonBoundCrossesLine(&crate, &along_z_far, &along_z_near));
}

UTEST(thirdperson, a_bound_beside_the_line_doesnt_cross_it) {
  vec near, far;

  near = At(BOX, 0, 0);
  far = At(BOX, 0, 4 * BOX);
  ASSERT_FALSE(ThirdPersonBoundCrossesLine(&crate, &near, &far));
}

UTEST(thirdperson, a_line_passing_over_a_bound_doesnt_cross_it) {
  vec near, far;

  near = At(0, BOX, 0);
  far = At(0, BOX, 4 * BOX);
  ASSERT_FALSE(ThirdPersonBoundCrossesLine(&crate, &near, &far));
}

UTEST(thirdperson, a_bound_past_the_lines_end_doesnt_cross_it) {
  vec end;

  end = At(0, 0, BOX);
  ASSERT_FALSE(ThirdPersonBoundCrossesLine(&crate, &along_z_near, &end));
}

UTEST(thirdperson, a_bound_before_the_lines_start_doesnt_cross_it) {
  vec start;

  start = At(0, 0, 3 * BOX);
  ASSERT_FALSE(ThirdPersonBoundCrossesLine(&crate, &start, &along_z_far));
}

UTEST(thirdperson, a_line_ending_inside_a_bound_crosses_it) {
  vec end;

  end = At(0, 0, 2 * BOX);
  ASSERT_TRUE(ThirdPersonBoundCrossesLine(&crate, &along_z_near, &end));
}

UTEST(thirdperson, a_slanted_line_through_a_bound_crosses_it) {
  vec near, far;

  near = At(-2 * BOX, BOX, 0);
  far = At(2 * BOX, -BOX, 4 * BOX);
  ASSERT_TRUE(ThirdPersonBoundCrossesLine(&crate, &near, &far));
}

UTEST(thirdperson, a_slanted_line_passing_a_bounds_corner_doesnt_cross_it) {
  vec near, far;

  near = At(0, 0, BOX / 2);
  far = At(2 * BOX, 0, BOX * 5 / 2);
  ASSERT_FALSE(ThirdPersonBoundCrossesLine(&crate, &near, &far));
}

UTEST(thirdperson, a_point_inside_a_bound_crosses_it) {
  vec inside;

  inside = At(0, 0, 2 * BOX);
  ASSERT_TRUE(ThirdPersonBoundCrossesLine(&crate, &inside, &inside));
}

UTEST(thirdperson, a_point_outside_a_bound_doesnt_cross_it) {
  ASSERT_FALSE(ThirdPersonBoundCrossesLine(&crate, &along_z_near, &along_z_near));
}

UTEST(thirdperson, a_line_across_the_level_crosses_a_bound_on_it) {
  vec near, far;

  near = At(0, 0, -0x7000000);
  far = At(0, 0, 0x7000000);
  ASSERT_TRUE(ThirdPersonBoundCrossesLine(&crate, &near, &far));
}

static const vec wanted_twice_as_far = { .x = 0, .y = 0, .z = 2 * THIRD_PERSON_DISTANCE };

UTEST(thirdperson, wanted_twice_as_far_out_the_camera_stops_within_half_a_box_of_a_wall) {
  vec camera;

  camera = CameraWithWallAt(WALL_Z, &wanted_twice_as_far);
  ASSERT_GE(camera.z, WALL_Z - BOX / 2);
}

UTEST(thirdperson, wanted_twice_as_far_out_the_camera_goes_all_the_way_with_nothing_solid) {
  vec camera;

  camera = ThirdPersonCameraClearOfSolid(&head_at_zero, &wanted_twice_as_far, &open_air);
  ASSERT_EQ(2 * THIRD_PERSON_DISTANCE, camera.z);
}

UTEST(thirdperson, wanted_at_his_head_the_camera_stays_there) {
  vec camera;

  camera = CameraWithWallAt(WALL_Z, &head_at_zero);
  ASSERT_EQ(0, camera.z);
}

static vec PlacedCameraLooking(int32_t pitch, const third_person_solid *solid) {
  first_person_look look = { .yaw = 0, .pitch = pitch };
  ang view_rotation;

  view_rotation = FirstPersonViewRot(&look);
  return ThirdPersonPlacedCamera(&head_at_zero, &view_rotation, solid);
}

#define FEET_Y (-FIRST_PERSON_EYE_HEIGHT)

UTEST(thirdperson, looking_up_the_camera_comes_no_lower_than_a_quarter_box_above_his_feet) {
  vec camera;

  camera = PlacedCameraLooking(THIRD_PERSON_PITCH_HIGHEST, &open_air);
  ASSERT_GE(camera.y, FEET_Y + THIRD_PERSON_FEET_CLEARANCE);
}

UTEST(thirdperson, looking_up_the_camera_comes_down_to_a_quarter_box_above_his_feet) {
  vec camera;

  camera = PlacedCameraLooking(THIRD_PERSON_PITCH_HIGHEST, &open_air);
  ASSERT_LE(camera.y, FEET_Y + THIRD_PERSON_FEET_CLEARANCE + BOX / 16);
}

UTEST(thirdperson, looking_up_the_camera_stays_on_the_line_out_from_his_head) {
  vec camera, behind;
  first_person_look look = { .yaw = 0, .pitch = THIRD_PERSON_PITCH_HIGHEST };
  ang view_rotation;

  view_rotation = FirstPersonViewRot(&look);
  behind = ThirdPersonCameraBehindHead(&head_at_zero, &view_rotation);
  camera = PlacedCameraLooking(THIRD_PERSON_PITCH_HIGHEST, &open_air);
  ASSERT_NEAR((double)behind.z / behind.y, (double)camera.z / camera.y, 0.01);
}

UTEST(thirdperson, looking_level_the_placed_camera_is_the_whole_distance_out) {
  vec camera;

  camera = PlacedCameraLooking(0, &open_air);
  ASSERT_EQ(THIRD_PERSON_DISTANCE, camera.z);
}

UTEST(thirdperson, the_placed_camera_stops_short_of_a_wall) {
  third_person_solid walled;
  int32_t wall_z;
  vec camera;

  wall_z = WALL_Z;
  walled.solid_at = SolidFrom;
  walled.context = &wall_z;
  camera = PlacedCameraLooking(0, &walled);
  ASSERT_LT(camera.z, WALL_Z - BOX / 4);
}

UTEST(thirdperson, a_camera_at_his_head_hides_him) {
  ASSERT_TRUE(ThirdPersonCameraHidesPlayer(&head_at_zero, &head_at_zero));
}

UTEST(thirdperson, a_camera_just_inside_a_box_of_his_head_hides_him) {
  vec camera;

  camera = At(0, 0, THIRD_PERSON_HIDES_PLAYER_WITHIN - 1);
  ASSERT_TRUE(ThirdPersonCameraHidesPlayer(&camera, &head_at_zero));
}

UTEST(thirdperson, a_camera_a_box_from_his_head_doesnt_hide_him) {
  vec camera;

  camera = At(0, 0, THIRD_PERSON_HIDES_PLAYER_WITHIN);
  ASSERT_FALSE(ThirdPersonCameraHidesPlayer(&camera, &head_at_zero));
}

UTEST(thirdperson, a_camera_three_quarters_of_a_box_from_his_head_doesnt_hide_him) {
  vec camera;

  camera = At(0, 0, BOX * 3 / 4);
  ASSERT_FALSE(ThirdPersonCameraHidesPlayer(&camera, &head_at_zero));
}

UTEST(thirdperson, a_camera_the_whole_distance_out_doesnt_hide_him) {
  ASSERT_FALSE(ThirdPersonCameraHidesPlayer(&wanted_behind, &head_at_zero));
}

UTEST(thirdperson, a_camera_across_the_level_doesnt_hide_him) {
  vec camera;

  camera = At(0x7000000, 0x7000000, 0x7000000);
  ASSERT_FALSE(ThirdPersonCameraHidesPlayer(&camera, &head_at_zero));
}

#define CRATE_CATEGORY 0x400

static third_person_object ACrateInView(void) {
  third_person_object crate;

  crate.view_on = 1;
  crate.is_player = 0;
  crate.on_screen_plane = 0;
  crate.model_missing = 0;
  crate.category = CRATE_CATEGORY;
  return crate;
}

UTEST(thirdperson, a_crate_in_the_way_may_be_left_out) {
  third_person_object object;

  object = ACrateInView();
  ASSERT_TRUE(ThirdPersonMayLeaveOut(&object));
}

UTEST(thirdperson, nothing_is_left_out_with_the_view_off) {
  third_person_object object;

  object = ACrateInView();
  object.view_on = 0;
  ASSERT_FALSE(ThirdPersonMayLeaveOut(&object));
}

UTEST(thirdperson, a_player_isnt_left_out) {
  third_person_object object;

  object = ACrateInView();
  object.is_player = 1;
  ASSERT_FALSE(ThirdPersonMayLeaveOut(&object));
}

UTEST(thirdperson, the_hud_isnt_left_out) {
  third_person_object object;

  object = ACrateInView();
  object.on_screen_plane = 1;
  ASSERT_FALSE(ThirdPersonMayLeaveOut(&object));
}

UTEST(thirdperson, an_enemy_isnt_left_out) {
  third_person_object object;

  object = ACrateInView();
  object.category = THIRD_PERSON_ENEMY_CATEGORY;
  ASSERT_FALSE(ThirdPersonMayLeaveOut(&object));
}

UTEST(thirdperson, an_object_without_its_model_isnt_left_out) {
  third_person_object object;

  object = ACrateInView();
  object.model_missing = 1;
  ASSERT_FALSE(ThirdPersonMayLeaveOut(&object));
}
