#include "utest.h"
#include "pc/firstperson.h"
#include "pc/coop.h"

/* who sees the level */
#define GAMES_CAMERA    0
#define THROUGH_THE_EYE 1

/* whether the player's model is the one with his hog in it */
#define MODEL_WITHOUT_HOG 0
#define MODEL_WITH_HOG    1

UTEST(firstperson, the_eye_is_above_the_players_feet_at_his_head) {
  vec feet = { .x = 1000, .y = 2000, .z = 3000 };
  vec eye;

  eye = FirstPersonEye(&feet);
  ASSERT_EQ(1000, eye.x);
  ASSERT_EQ(2000 + FIRST_PERSON_EYE_HEIGHT, eye.y);
  ASSERT_EQ(3000, eye.z);
}

UTEST(firstperson, a_look_starts_level_the_way_the_games_camera_is_turned) {
  first_person_look look;
  ang camera_rot = { .y = -0x90, .x = 0x1200, .z = 0x10 };

  look = FirstPersonFlatLookAlong(&camera_rot);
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

#define SPINNING     1
#define NOT_SPINNING 0
#define EVEN_FRAME   10
#define ODD_FRAME    11

static const first_person_look steady_look = { .yaw = 0x300, .pitch = -0x80 };

UTEST(firstperson, the_view_is_steady_when_the_player_isnt_spinning) {
  first_person_look shaken = FirstPersonShaken(&steady_look, NOT_SPINNING, EVEN_FRAME);

  ASSERT_EQ(steady_look.yaw, shaken.yaw);
  ASSERT_EQ(steady_look.pitch, shaken.pitch);
}

UTEST(firstperson, a_spin_turns_the_view_a_little_and_tilts_it_half_as_much) {
  first_person_look shaken = FirstPersonShaken(&steady_look, SPINNING, EVEN_FRAME);

  ASSERT_EQ(steady_look.yaw + FIRST_PERSON_SPIN_SHAKE, shaken.yaw);
  ASSERT_EQ(steady_look.pitch + FIRST_PERSON_SPIN_SHAKE/2, shaken.pitch);
}

UTEST(firstperson, a_spins_next_frame_turns_the_view_the_other_way) {
  first_person_look shaken = FirstPersonShaken(&steady_look, SPINNING, ODD_FRAME);

  ASSERT_EQ(steady_look.yaw - FIRST_PERSON_SPIN_SHAKE, shaken.yaw);
}


static const first_person_scene playing_a_level = {
  .setting_on = 1, .in_level = 1, .cam_mode = 5, .death_cam = 0, .in_demo = 0,
};

UTEST(firstperson, applies_while_playing_a_level_with_the_setting_on) {
  ASSERT_TRUE(FirstPersonApplies(&playing_a_level));
}

UTEST(firstperson, doesnt_apply_with_the_setting_off) {
  first_person_scene scene = playing_a_level;

  scene.setting_on = 0;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

UTEST(firstperson, doesnt_apply_outside_a_level) {
  first_person_scene scene = playing_a_level;

  scene.in_level = 0;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

UTEST(firstperson, doesnt_apply_while_the_camera_moves_itself_along_its_path) {
  first_person_scene scene = playing_a_level;

  scene.cam_mode = 1;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

UTEST(firstperson, doesnt_apply_on_a_cutscenes_other_kind_of_path) {
  first_person_scene scene = playing_a_level;

  scene.cam_mode = 3;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

UTEST(firstperson, doesnt_apply_on_the_maps_path) {
  first_person_scene scene = playing_a_level;

  scene.cam_mode = 7;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

UTEST(firstperson, doesnt_apply_on_the_maps_other_kind_of_path) {
  first_person_scene scene = playing_a_level;

  scene.cam_mode = 8;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

UTEST(firstperson, doesnt_apply_while_the_camera_circles_a_dying_player) {
  first_person_scene scene = playing_a_level;

  scene.death_cam = 1;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

UTEST(firstperson, doesnt_apply_in_a_demo) {
  first_person_scene scene = playing_a_level;

  scene.in_demo = 1;
  ASSERT_FALSE(FirstPersonApplies(&scene));
}

#define DEFAULT_SENSITIVITY SETTINGS_LOOK_SENSITIVITY_DEFAULT
#define DOUBLE_SENSITIVITY  (2 * DEFAULT_SENSITIVITY)
#define FIFTH_SENSITIVITY   (DEFAULT_SENSITIVITY / 5)

UTEST(firstperson, moving_the_mouse_right_turns_the_look_right) {
  first_person_look look = { .yaw = 0x100, .pitch = 0 };
  first_person_mouse mouse = { 0 };

  FirstPersonMouseLook(&look, &mouse, 10, 0, DEFAULT_SENSITIVITY);
  ASSERT_EQ(0x100 - 10, look.yaw);
}

UTEST(firstperson, moving_the_mouse_down_looks_down) {
  first_person_look look = { .yaw = 0, .pitch = 0 };
  first_person_mouse mouse = { 0 };

  FirstPersonMouseLook(&look, &mouse, 0, 10, DEFAULT_SENSITIVITY);
  ASSERT_EQ(-10, look.pitch);
}

UTEST(firstperson, the_mouse_turns_the_look_further_at_a_higher_sensitivity) {
  first_person_look look = { .yaw = 0x100, .pitch = 0 };
  first_person_mouse mouse = { 0 };

  FirstPersonMouseLook(&look, &mouse, 10, 0, DOUBLE_SENSITIVITY);
  ASSERT_EQ(0x100 - 20, look.yaw);
}

UTEST(firstperson, a_mouse_move_too_small_to_turn_the_look_adds_to_the_next) {
  first_person_look look = { .yaw = 0x100, .pitch = 0 };
  first_person_mouse mouse = { 0 };

  FirstPersonMouseLook(&look, &mouse, 3, 0, FIFTH_SENSITIVITY);
  FirstPersonMouseLook(&look, &mouse, 2, 0, FIFTH_SENSITIVITY);
  ASSERT_EQ(0x100 - 1, look.yaw);
}

UTEST(firstperson, a_leftward_mouse_move_too_small_to_turn_the_look_adds_to_the_next) {
  first_person_look look = { .yaw = 0x100, .pitch = 0 };
  first_person_mouse mouse = { 0 };

  FirstPersonMouseLook(&look, &mouse, -3, 0, FIFTH_SENSITIVITY);
  FirstPersonMouseLook(&look, &mouse, -2, 0, FIFTH_SENSITIVITY);
  ASSERT_EQ(0x100 + 1, look.yaw);
}

UTEST(firstperson, the_stick_pushed_right_turns_the_look_right) {
  first_person_look look = { .yaw = 0x400, .pitch = 0 };

  FirstPersonStickLook(&look, FIRST_PERSON_STICK_FULL, 0, DEFAULT_SENSITIVITY);
  ASSERT_EQ(0x400 - FIRST_PERSON_STICK_TURN, look.yaw);
}

UTEST(firstperson, the_stick_pushed_down_looks_down) {
  first_person_look look = { .yaw = 0, .pitch = 0 };

  FirstPersonStickLook(&look, 0, FIRST_PERSON_STICK_FULL, DEFAULT_SENSITIVITY);
  ASSERT_EQ(-FIRST_PERSON_STICK_TURN, look.pitch);
}

UTEST(firstperson, the_stick_pushed_left_turns_the_look_left) {
  first_person_look look = { .yaw = 0x400, .pitch = 0 };

  FirstPersonStickLook(&look, -FIRST_PERSON_STICK_FULL, 0, DEFAULT_SENSITIVITY);
  ASSERT_EQ(0x400 + FIRST_PERSON_STICK_TURN, look.yaw);
}

UTEST(firstperson, a_stick_resting_just_off_centre_doesnt_turn_the_look) {
  first_person_look look = { .yaw = 0x400, .pitch = 0x10 };

  FirstPersonStickLook(
    &look,
    FIRST_PERSON_STICK_REST,
    -FIRST_PERSON_STICK_REST,
    DEFAULT_SENSITIVITY);
  ASSERT_EQ(0x400, look.yaw);
  ASSERT_EQ(0x10, look.pitch);
}

UTEST(firstperson, the_stick_turns_the_look_slower_pushed_part_way) {
  first_person_look look = { .yaw = 0x400, .pitch = 0 };
  int32_t half_way;

  half_way = FIRST_PERSON_STICK_REST + (FIRST_PERSON_STICK_FULL - FIRST_PERSON_STICK_REST) / 2;
  FirstPersonStickLook(&look, half_way, 0, DEFAULT_SENSITIVITY);
  ASSERT_EQ(0x400 - FIRST_PERSON_STICK_TURN / 2, look.yaw);
}

UTEST(firstperson, the_stick_turns_the_look_further_at_a_higher_sensitivity) {
  first_person_look look = { .yaw = 0x400, .pitch = 0 };

  FirstPersonStickLook(&look, FIRST_PERSON_STICK_FULL, 0, DOUBLE_SENSITIVITY);
  ASSERT_EQ(0x400 - 2 * FIRST_PERSON_STICK_TURN, look.yaw);
}

UTEST(firstperson, the_player_seen_through_isnt_drawn) {
  ASSERT_TRUE(FirstPersonHidesPlayer(THROUGH_THE_EYE, COOP_PLAYER_ONE, MODEL_WITHOUT_HOG));
}

UTEST(firstperson, the_player_seen_through_is_drawn_when_his_model_has_his_hog_in_it) {
  ASSERT_FALSE(FirstPersonHidesPlayer(THROUGH_THE_EYE, COOP_PLAYER_ONE, MODEL_WITH_HOG));
}

UTEST(firstperson, the_other_player_is_drawn) {
  ASSERT_FALSE(FirstPersonHidesPlayer(THROUGH_THE_EYE, COOP_PLAYER_TWO, MODEL_WITHOUT_HOG));
}

UTEST(firstperson, player_one_is_drawn_when_the_view_isnt_through_his_eyes) {
  ASSERT_FALSE(FirstPersonHidesPlayer(GAMES_CAMERA, COOP_PLAYER_ONE, MODEL_WITHOUT_HOG));
}

UTEST(firstperson, the_player_seen_through_moves_the_way_he_looks) {
  first_person_look look = { .yaw = 0x300, .pitch = 0x40 };

  ASSERT_EQ(0x300, FirstPersonControlYaw(THROUGH_THE_EYE, COOP_PLAYER_ONE, &look, 0x100));
}

UTEST(firstperson, the_other_player_moves_by_the_games_camera) {
  first_person_look look = { .yaw = 0x300, .pitch = 0 };

  ASSERT_EQ(0x100, FirstPersonControlYaw(THROUGH_THE_EYE, COOP_PLAYER_TWO, &look, 0x100));
}

UTEST(firstperson, a_crate_seen_through_the_eye_is_drawn_again_for_its_back) {
  ASSERT_TRUE(FirstPersonDrawsBackOf(THROUGH_THE_EYE, GOOL_BOX_TYPE));
}

UTEST(firstperson, a_crate_seen_by_the_games_camera_is_drawn_once) {
  ASSERT_FALSE(FirstPersonDrawsBackOf(GAMES_CAMERA, GOOL_BOX_TYPE));
}

UTEST(firstperson, an_object_that_isnt_a_crate_is_drawn_once) {
  ASSERT_FALSE(FirstPersonDrawsBackOf(THROUGH_THE_EYE, GOOL_BOX_TYPE + 1));
}

UTEST(firstperson, a_boulder_dash_pillar_seen_through_the_eye_is_drawn_again_for_its_back) {
  int drawn = FirstPersonDrawsBackOfPillar(
    THROUGH_THE_EYE,
    LID_BOULDERDASH,
    FIRST_PERSON_PILLAR_CODE);

  ASSERT_TRUE(drawn);
}


UTEST(firstperson, a_pillar_seen_by_the_games_camera_is_drawn_once) {
  int drawn = FirstPersonDrawsBackOfPillar(
    GAMES_CAMERA,
    LID_BOULDERDASH,
    FIRST_PERSON_PILLAR_CODE);

  ASSERT_FALSE(drawn);
}

UTEST(firstperson, a_pillar_on_another_level_is_drawn_once) {
  int drawn = FirstPersonDrawsBackOfPillar(
    THROUGH_THE_EYE,
    LID_TEMPLERUINS,
    FIRST_PERSON_PILLAR_CODE);

  ASSERT_FALSE(drawn);
}

UTEST(firstperson, a_boulder_level_object_that_isnt_a_pillar_is_drawn_once) {
  int drawn = FirstPersonDrawsBackOfPillar(
    THROUGH_THE_EYE,
    LID_BOULDERDASH,
    FIRST_PERSON_WUMPA_CODE);

  ASSERT_FALSE(drawn);
}

UTEST(firstperson, turned_round_faces_the_opposite_way) {
  ang rot = { .y = 0x10, .x = 0x300, .z = 0x20 };

  ASSERT_EQ(0xB00, FirstPersonTurnedRound(&rot).x);
}

UTEST(firstperson, turned_round_keeps_its_tilt) {
  ang rot = { .y = 0x10, .x = 0x300, .z = 0x20 };

  ASSERT_EQ(0x10, FirstPersonTurnedRound(&rot).y);
}

static const first_person_sprite wumpa_in_the_level = {
  .code = FIRST_PERSON_WUMPA_CODE, .shows_fruit = 1, .status_b = 0,
};

UTEST(firstperson, a_wumpa_fruit_in_the_level_seen_through_the_eye_glows) {
  ASSERT_TRUE(FirstPersonGlows(THROUGH_THE_EYE, &wumpa_in_the_level));
}

UTEST(firstperson, a_wumpa_fruit_seen_by_the_games_camera_doesnt_glow) {
  ASSERT_FALSE(FirstPersonGlows(GAMES_CAMERA, &wumpa_in_the_level));
}

UTEST(firstperson, a_life_which_shares_the_wumpa_fruits_code_doesnt_glow) {
  first_person_sprite life = wumpa_in_the_level;

  life.shows_fruit = 0;
  ASSERT_FALSE(FirstPersonGlows(THROUGH_THE_EYE, &life));
}

UTEST(firstperson, a_sprite_of_another_code_doesnt_glow) {
  first_person_sprite other = wumpa_in_the_level;

  other.code = "BoxsC";
  ASSERT_FALSE(FirstPersonGlows(THROUGH_THE_EYE, &other));
}

UTEST(firstperson, the_huds_wumpa_fruit_doesnt_glow) {
  first_person_sprite on_the_hud = wumpa_in_the_level;

  on_the_hud.status_b = GOOL_FLAG_CAMERA_PLANE;
  ASSERT_FALSE(FirstPersonGlows(THROUGH_THE_EYE, &on_the_hud));
}

UTEST(firstperson, a_wumpa_fruit_flying_to_the_hud_doesnt_glow) {
  first_person_sprite collected = wumpa_in_the_level;

  collected.status_b = GOOL_FLAG_2D;
  ASSERT_FALSE(FirstPersonGlows(THROUGH_THE_EYE, &collected));
}

UTEST(firstperson, his_standing_model_is_put_so_the_eye_is_in_his_face) {
  vec eye = { .x = 500000, .y = 600000, .z = 700000 };
  ang looking_level = { 0 };
  tween_pose model;

  model = FirstPersonSnoutModelPose(&eye, &looking_level);
  ASSERT_EQ(500000 + FIRST_PERSON_FACE_ACROSS * FIRST_PERSON_MODEL_UNIT, model.trans.x);
  ASSERT_EQ(600000 - FIRST_PERSON_FACE_UP * FIRST_PERSON_MODEL_UNIT, model.trans.y);
  ASSERT_EQ(700000 + FIRST_PERSON_FACE_FORWARD * FIRST_PERSON_MODEL_UNIT, model.trans.z);
}

UTEST(firstperson, his_standing_model_is_its_own_width_and_height) {
  vec eye = { 0 };
  ang looking_level = { 0 };
  tween_pose model;

  model = FirstPersonSnoutModelPose(&eye, &looking_level);
  ASSERT_EQ(FIRST_PERSON_MODEL_SCALE, model.scale.x);
  ASSERT_EQ(FIRST_PERSON_MODEL_SCALE, model.scale.y);
}

UTEST(firstperson, his_standing_model_is_stretched_forward) {
  vec eye = { 0 };
  ang looking_level = { 0 };
  tween_pose model;

  model = FirstPersonSnoutModelPose(&eye, &looking_level);
  ASSERT_EQ(
    FIRST_PERSON_MODEL_SCALE * FIRST_PERSON_SNOUT_STRETCH_PERCENT / 100,
    model.scale.z);
}

UTEST(firstperson, his_standing_model_swings_round_the_eye_as_the_view_turns) {
  vec eye = { .x = 500000, .y = 600000, .z = 700000 };
  ang a_quarter_turn = { .x = 0x400 };
  tween_pose model;

  model = FirstPersonSnoutModelPose(&eye, &a_quarter_turn);
  ASSERT_EQ(500000 + FIRST_PERSON_FACE_FORWARD * FIRST_PERSON_MODEL_UNIT, model.trans.x);
  ASSERT_EQ(600000 - FIRST_PERSON_FACE_UP * FIRST_PERSON_MODEL_UNIT, model.trans.y);
  ASSERT_EQ(700000 - FIRST_PERSON_FACE_ACROSS * FIRST_PERSON_MODEL_UNIT, model.trans.z);
}

UTEST(firstperson, his_standing_model_swings_over_the_eye_as_the_view_tilts) {
  vec eye = { .x = 500000, .y = 600000, .z = 700000 };
  ang straight_up = { .y = 0x400 };
  tween_pose model;

  model = FirstPersonSnoutModelPose(&eye, &straight_up);
  ASSERT_EQ(500000 + FIRST_PERSON_FACE_ACROSS * FIRST_PERSON_MODEL_UNIT, model.trans.x);
  ASSERT_EQ(600000 - FIRST_PERSON_FACE_FORWARD * FIRST_PERSON_MODEL_UNIT, model.trans.y);
  ASSERT_EQ(700000 - FIRST_PERSON_FACE_UP * FIRST_PERSON_MODEL_UNIT, model.trans.z);
}

UTEST(firstperson, his_standing_model_faces_the_way_the_view_looks) {
  vec eye = { 0 };
  ang view_rotation = { .y = 0x40, .x = 0x300 };
  tween_pose model;

  model = FirstPersonSnoutModelPose(&eye, &view_rotation);
  ASSERT_EQ(0xB00, model.rot.x);
  ASSERT_EQ(0x40, model.rot.y);
  ASSERT_EQ(0x300, model.rot.z);
}

/* a standing frame whose vertices are where their own numbers say: three back in his face, one out on his snout */
static svtx_frame *FrameWithOneSnoutVertex(uint32_t *words) {
  svtx_frame *frame = reinterpret_cast<svtx_frame*>(words);

  frame->x = frame->y = frame->z = 128;
  frame->vertices[0].z = FIRST_PERSON_SNOUT_FROM - 3;
  frame->vertices[1].z = FIRST_PERSON_SNOUT_FROM - 2;
  frame->vertices[2].z = FIRST_PERSON_SNOUT_FROM - 1;
  frame->vertices[3].z = FIRST_PERSON_SNOUT_FROM;
  return frame;
}

#define CORNER(vertex) ((vertex) * sizeof(svtx_vertex))

UTEST(firstperson, a_polygon_reaching_out_onto_his_snout_is_of_it) {
  uint32_t words[32] = { 0 };
  tgeo_polygon poly = { .a_idx = CORNER(0), .b_idx = CORNER(1), .c_idx = CORNER(3) };

  ASSERT_TRUE(FirstPersonPolyIsOfSnout(FrameWithOneSnoutVertex(words), &poly));
}

UTEST(firstperson, a_polygon_back_in_his_face_isnt_of_his_snout) {
  uint32_t words[32] = { 0 };
  tgeo_polygon poly = { .a_idx = CORNER(0), .b_idx = CORNER(1), .c_idx = CORNER(2) };

  ASSERT_FALSE(FirstPersonPolyIsOfSnout(FrameWithOneSnoutVertex(words), &poly));
}

#define SNOUT_SETTING_ON  1
#define SNOUT_SETTING_OFF 0
#define MODEL_IS_CRASH    1
#define MODEL_IS_ANOTHER  0

UTEST(firstperson, crashs_snout_shows_with_its_setting_on) {
  ASSERT_TRUE(FirstPersonShowsSnout(SNOUT_SETTING_ON, MODEL_IS_CRASH));
}

UTEST(firstperson, no_snout_shows_with_its_setting_off) {
  ASSERT_FALSE(FirstPersonShowsSnout(SNOUT_SETTING_OFF, MODEL_IS_CRASH));
}

UTEST(firstperson, no_snout_shows_for_another_character) {
  ASSERT_FALSE(FirstPersonShowsSnout(SNOUT_SETTING_ON, MODEL_IS_ANOTHER));
}

#define FRAME_WORDS   340 /* room for a frame's vertices up to his nose's tip */

/* a frame with his nose's tip that far up */
static svtx_frame *FrameWithSnoutTipHeight(uint32_t *words, int up) {
  svtx_frame *frame = reinterpret_cast<svtx_frame*>(words);

  frame->y = 128;
  frame->vertices[FIRST_PERSON_SNOUT_TIP].y = up;
  return frame;
}

#define HIGHEST_TIP_HEIGHT 100

UTEST(firstperson, the_snout_doesnt_dip_in_the_frame_his_nose_is_highest_in) {
  uint32_t low_words[FRAME_WORDS] = { 0 }, high_words[FRAME_WORDS] = { 0 };
  svtx_frame *frames[2];

  frames[0] = FrameWithSnoutTipHeight(low_words, HIGHEST_TIP_HEIGHT - 4);
  frames[1] = FrameWithSnoutTipHeight(high_words, HIGHEST_TIP_HEIGHT);
  ASSERT_EQ(0, FirstPersonSnoutDip(frames, 2, 1));
}

UTEST(firstperson, the_snout_dips_a_share_of_how_far_his_nose_is_below_its_highest) {
  uint32_t low_words[FRAME_WORDS] = { 0 }, high_words[FRAME_WORDS] = { 0 };
  svtx_frame *frames[2];

  frames[0] = FrameWithSnoutTipHeight(low_words, HIGHEST_TIP_HEIGHT - 4);
  frames[1] = FrameWithSnoutTipHeight(high_words, HIGHEST_TIP_HEIGHT);
  ASSERT_EQ(
    4 * FIRST_PERSON_MODEL_UNIT * FIRST_PERSON_DIP_PERCENT / 100,
    FirstPersonSnoutDip(frames, 2, 0));
}

UTEST(firstperson, the_snout_dips_no_further_than_its_limit) {
  uint32_t low_words[FRAME_WORDS] = { 0 }, high_words[FRAME_WORDS] = { 0 };
  svtx_frame *frames[2];

  frames[0] = FrameWithSnoutTipHeight(low_words, HIGHEST_TIP_HEIGHT - 90);
  frames[1] = FrameWithSnoutTipHeight(high_words, HIGHEST_TIP_HEIGHT);
  ASSERT_EQ(FIRST_PERSON_DIP_MAX, FirstPersonSnoutDip(frames, 2, 0));
}

#define PICTURE_ROWS 216
/*
 * a screen 160 from the eye: a look 45 degrees up or down puts the horizon
 * 100 rows from the middle
 */
#define NEAR_SCREEN_PROJ 160
#define LOOK_45_DEGREES 0x200

UTEST(firstperson, looking_up_moves_the_horizon_down_the_picture) {
  ASSERT_EQ(208, FirstPersonHorizonRow(LOOK_45_DEGREES, NEAR_SCREEN_PROJ, PICTURE_ROWS));
}

UTEST(firstperson, looking_down_moves_the_horizon_up_the_picture) {
  ASSERT_EQ(8, FirstPersonHorizonRow(-LOOK_45_DEGREES, NEAR_SCREEN_PROJ, PICTURE_ROWS));
}

UTEST(firstperson, a_horizon_below_the_picture_is_at_its_last_row) {
  int row;

  row = FirstPersonHorizonRow(
    FIRST_PERSON_PITCH_MAX,
    FIRST_PERSON_SCREEN_PROJ,
    PICTURE_ROWS);
  ASSERT_EQ(PICTURE_ROWS, row);
}

UTEST(firstperson, a_horizon_above_the_picture_is_at_its_first_row) {
  int row;

  row = FirstPersonHorizonRow(
    -FIRST_PERSON_PITCH_MAX,
    FIRST_PERSON_SCREEN_PROJ,
    PICTURE_ROWS);
  ASSERT_EQ(0, row);
}

UTEST(firstperson, the_games_own_camera_keeps_the_levels_sky_split_row) {
  int row;

  row = FirstPersonSkySplitRow(
    GAMES_CAMERA,
    90,
    LOOK_45_DEGREES,
    NEAR_SCREEN_PROJ,
    PICTURE_ROWS);
  ASSERT_EQ(90, row);
}

UTEST(firstperson, through_the_eye_the_sky_splits_on_the_horizon) {
  int row;

  row = FirstPersonSkySplitRow(
    THROUGH_THE_EYE,
    90,
    LOOK_45_DEGREES,
    NEAR_SCREEN_PROJ,
    PICTURE_ROWS);
  ASSERT_EQ(208, row);
}

#define APPLIES       1
#define DOESNT_APPLY  0
#define PAUSED        1
#define UNPAUSED      0
#define REPLAYING     1
#define NOT_REPLAYING 0

UTEST(firstperson, the_player_turns_the_look_while_first_person_applies) {
  ASSERT_TRUE(FirstPersonPlayerTurnsLook(APPLIES, UNPAUSED, NOT_REPLAYING));
}

UTEST(firstperson, the_player_doesnt_turn_the_look_while_first_person_doesnt_apply) {
  ASSERT_FALSE(FirstPersonPlayerTurnsLook(DOESNT_APPLY, UNPAUSED, NOT_REPLAYING));
}

UTEST(firstperson, the_player_doesnt_turn_the_look_while_the_game_is_paused) {
  ASSERT_FALSE(FirstPersonPlayerTurnsLook(APPLIES, PAUSED, NOT_REPLAYING));
}

UTEST(firstperson, the_player_doesnt_turn_the_look_while_a_replay_plays) {
  ASSERT_FALSE(FirstPersonPlayerTurnsLook(APPLIES, UNPAUSED, REPLAYING));
}

#define APPLIED_BEFORE 1
#define JUST_STARTED   0
#define PLACED         1
#define WALKED         0

UTEST(firstperson, the_look_starts_again_when_first_person_starts) {
  ASSERT_TRUE(FirstPersonLookStartsAgain(JUST_STARTED, WALKED));
}

UTEST(firstperson, the_look_starts_again_when_the_player_is_placed) {
  ASSERT_TRUE(FirstPersonLookStartsAgain(APPLIED_BEFORE, PLACED));
}

UTEST(firstperson, the_look_is_kept_while_the_player_walks) {
  ASSERT_FALSE(FirstPersonLookStartsAgain(APPLIED_BEFORE, WALKED));
}
