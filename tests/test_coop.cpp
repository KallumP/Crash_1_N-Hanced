#include <string.h>
#include "utest.h"
#include "globals.h"
#include "pad.h"
#include "pc/boxhud.h"
#include "pc/coop.h"
#include "pc/fling.h"
#include "pc/pad.h"
#include "pc/titlestate.h"
#include "pc/tween.h"

extern pad pads[2];
extern gool_handle handles[8];

static void UsePlayerSlots(gool_object *slots) {
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++)
    players[idx] = &slots[idx];
}

UTEST(coop, player_two_joins_a_level_when_two_players_is_on) {
  ASSERT_TRUE(CoopPlayerTwoJoins(1, 0, 0));
}

UTEST(coop, player_two_stays_out_when_two_players_is_off) {
  ASSERT_FALSE(CoopPlayerTwoJoins(0, 0, 0));
}

UTEST(coop, player_two_stays_off_the_title_screen) {
  ASSERT_FALSE(CoopPlayerTwoJoins(1, 1, 0));
}

UTEST(coop, player_two_stays_out_of_a_demo) {
  ASSERT_FALSE(CoopPlayerTwoJoins(1, 0, 1));
}

UTEST(coop, player_two_carries_player_one_through_hog_wild) {
  ASSERT_TRUE(CoopPlayerTwoCarries(1, LID_HOGWILD, 0));
}

UTEST(coop, player_two_carries_player_one_through_whole_hog) {
  ASSERT_TRUE(CoopPlayerTwoCarries(1, LID_WHOLEHOG, 0));
}

UTEST(coop, player_two_carries_no_one_through_a_level_on_foot) {
  ASSERT_FALSE(CoopPlayerTwoCarries(1, LID_BOULDERS, 0));
}

UTEST(coop, no_one_carries_player_one_with_two_players_off) {
  ASSERT_FALSE(CoopPlayerTwoCarries(0, LID_HOGWILD, 0));
}

UTEST(coop, no_one_carries_player_one_in_a_demo) {
  ASSERT_FALSE(CoopPlayerTwoCarries(1, LID_HOGWILD, 1));
}

UTEST(coop, the_rider_steers_the_ride) {
  pad rider = { .held = PAD_LEFT }, carrier = { 0 };

  ASSERT_EQ((uint32_t)PAD_LEFT, CoopRidePad(rider, carrier).held);
}

UTEST(coop, the_carriers_d_pad_doesnt_steer_the_ride) {
  pad rider = { 0 }, carrier = { .held = PAD_RIGHT };

  ASSERT_EQ(0u, CoopRidePad(rider, carrier).held);
}

UTEST(coop, the_carrier_makes_the_ride_jump) {
  pad rider = { 0 }, carrier = { .tapped = PAD_CROSS, .held = PAD_CROSS };
  pad ride;

  ride = CoopRidePad(rider, carrier);
  ASSERT_EQ((uint32_t)PAD_CROSS, ride.tapped);
  ASSERT_EQ((uint32_t)PAD_CROSS, ride.held);
}

UTEST(coop, the_riders_jump_button_doesnt_jump_the_ride) {
  pad rider = { .tapped = PAD_CROSS, .held = PAD_CROSS }, carrier = { 0 };
  pad ride;

  ride = CoopRidePad(rider, carrier);
  ASSERT_EQ(0u, ride.tapped);
  ASSERT_EQ(0u, ride.held);
}

UTEST(coop, the_ride_remembers_the_carriers_jump_on_the_frames_before) {
  pad rider = { 0 }, carrier = { 0 };
  pad ride;

  carrier.held_prev = PAD_CROSS;
  carrier.tapped_prev = PAD_CROSS;
  carrier.held_prev2 = PAD_CROSS;
  ride = CoopRidePad(rider, carrier);
  ASSERT_EQ((uint32_t)PAD_CROSS, ride.held_prev);
  ASSERT_EQ((uint32_t)PAD_CROSS, ride.tapped_prev);
  ASSERT_EQ((uint32_t)PAD_CROSS, ride.held_prev2);
}

#define ONE_PLAYER 0
#define TWO_PLAYERS 1

UTEST(coop, a_level_screen_shows_the_players_looks) {
  ASSERT_TRUE(CoopScreenShowsOutfits(ONE_PLAYER, LID_BOULDERS, NO_TITLE_SCREEN));
}

UTEST(coop, the_island_map_shows_the_players_looks) {
  ASSERT_TRUE(CoopScreenShowsOutfits(ONE_PLAYER, LID_TITLE, TITLE_STATE_MAP));
}

UTEST(coop, the_game_over_screen_shows_the_players_looks_in_co_op) {
  ASSERT_TRUE(CoopScreenShowsOutfits(TWO_PLAYERS, LID_TITLE, TITLE_STATE_GAME_OVER));
}

UTEST(coop, the_game_over_screen_shows_player_ones_look_playing_alone) {
  ASSERT_TRUE(CoopScreenShowsOutfits(ONE_PLAYER, LID_TITLE, TITLE_STATE_GAME_OVER));
}

UTEST(coop, the_password_screen_shows_no_looks) {
  ASSERT_FALSE(CoopScreenShowsOutfits(TWO_PLAYERS, LID_TITLE, TITLE_STATE_PASSWORD));
}

UTEST(coop, the_intro_shows_no_looks) {
  ASSERT_FALSE(CoopScreenShowsOutfits(TWO_PLAYERS, LID_INTRO, NO_TITLE_SCREEN));
}

UTEST(coop, the_main_menu_shows_the_players_looks_in_co_op) {
  ASSERT_TRUE(CoopScreenShowsOutfits(TWO_PLAYERS, LID_TITLE, TITLE_STATE_MAIN_MENU));
}

UTEST(coop, the_main_menu_shows_crash_as_himself_playing_alone) {
  ASSERT_FALSE(CoopScreenShowsOutfits(ONE_PLAYER, LID_TITLE, TITLE_STATE_MAIN_MENU));
}

UTEST(coop, the_level_end_screen_shows_the_players_looks) {
  ASSERT_TRUE(CoopScreenShowsOutfits(ONE_PLAYER, LID_LEVELEND, NO_TITLE_SCREEN));
}

UTEST(coop, player_one_is_drawn_as_himself) {
  gool_object slots[GOOL_PLAYER_COUNT], follower;

  UsePlayerSlots(slots);
  ASSERT_EQ(COOP_PLAYER_ONE, CoopDrawnAsPlayer(&slots[COOP_PLAYER_ONE], &follower));
}

UTEST(coop, the_follower_is_drawn_as_player_two) {
  gool_object slots[GOOL_PLAYER_COUNT], follower;

  UsePlayerSlots(slots);
  ASSERT_EQ(COOP_PLAYER_TWO, CoopDrawnAsPlayer(&follower, &follower));
}

static vec one_spot = { 0x10000, 0x20000, 0x30000 }; /* where player one stands */
static int32_t floor_ends_x; /* FloorUpTo's floor reaches this far along x */

static int FloorEverywhere(vec *trans) {
  return 1;
}

static int FloorUpTo(vec *trans) {
  return trans->x <= floor_ends_x;
}

static int NoFloor(vec *trans) {
  return 0;
}

UTEST(coop, player_two_starts_two_boxes_beside_player_one) {
  vec spot = CoopSpawnBeside(one_spot, FloorEverywhere);

  ASSERT_EQ(one_spot.x + COOP_BESIDE_DISTANCE, spot.x);
  ASSERT_EQ(one_spot.y, spot.y);
  ASSERT_EQ(one_spot.z, spot.z);
}

UTEST(coop, with_no_floor_two_boxes_away_player_two_starts_half_a_box_nearer) {
  floor_ends_x = one_spot.x + COOP_BESIDE_DISTANCE - 1;
  ASSERT_EQ(one_spot.x + COOP_BESIDE_DISTANCE - COOP_BESIDE_STEP,
    CoopSpawnBeside(one_spot, FloorUpTo).x);
}

UTEST(coop, player_two_starts_at_the_furthest_spot_with_floor) {
  floor_ends_x = one_spot.x + COOP_BESIDE_STEP;
  ASSERT_EQ(one_spot.x + COOP_BESIDE_STEP, CoopSpawnBeside(one_spot, FloorUpTo).x);
}

UTEST(coop, with_no_floor_beside_him_player_two_starts_on_player_ones_spot) {
  vec spot = CoopSpawnBeside(one_spot, NoFloor);

  ASSERT_EQ(one_spot.x, spot.x);
  ASSERT_EQ(one_spot.y, spot.y);
  ASSERT_EQ(one_spot.z, spot.z);
}

static const coop_spawn_spot spots[] = {
  { LID_BOULDERS, { 0x100000, 0x200000, 0x300000 }, { -0x32000, 0, 0 } },
  { LID_THELAB,   { 0x400000, 0x500000, 0x600000 }, { 0, 0, 0x19000 } },
};
static const vec boulders_spot = { 0x100000, 0x200000, 0x300000 };

UTEST(coop, a_spawn_spot_is_found_for_its_level_where_player_one_spawns) {
  ASSERT_TRUE(CoopSpawnSpot(spots, 2, LID_BOULDERS, boulders_spot) == &spots[0]);
}

UTEST(coop, a_spawn_spot_is_found_with_player_one_under_a_box_from_it) {
  vec near = { boulders_spot.x + COOP_SPOT_REACH - 1,
    boulders_spot.y - COOP_SPOT_REACH + 1, boulders_spot.z };

  ASSERT_TRUE(CoopSpawnSpot(spots, 2, LID_BOULDERS, near) == &spots[0]);
}

UTEST(coop, no_spawn_spot_is_found_with_player_one_a_box_or_more_from_it_along_z) {
  vec far = { boulders_spot.x, boulders_spot.y, boulders_spot.z + COOP_SPOT_REACH };

  ASSERT_TRUE(CoopSpawnSpot(spots, 2, LID_BOULDERS, far) == 0);
}

UTEST(coop, no_spawn_spot_is_found_with_player_one_a_box_or_more_from_it_along_x) {
  vec far = { boulders_spot.x - COOP_SPOT_REACH, boulders_spot.y, boulders_spot.z };

  ASSERT_TRUE(CoopSpawnSpot(spots, 2, LID_BOULDERS, far) == 0);
}

UTEST(coop, no_spawn_spot_is_found_with_player_one_a_box_or_more_from_it_along_y) {
  vec far = { boulders_spot.x, boulders_spot.y + COOP_SPOT_REACH, boulders_spot.z };

  ASSERT_TRUE(CoopSpawnSpot(spots, 2, LID_BOULDERS, far) == 0);
}

UTEST(coop, no_spawn_spot_is_found_at_its_spot_in_another_level) {
  ASSERT_TRUE(CoopSpawnSpot(spots, 2, LID_BOULDERDASH, boulders_spot) == 0);
}

UTEST(coop, player_two_starts_at_the_spawn_spots_offset_from_player_one) {
  vec near = { boulders_spot.x + 0x100, boulders_spot.y, boulders_spot.z };
  vec spot = CoopPlayerTwoSpawn(spots, 2, LID_BOULDERS, near, FloorEverywhere);

  ASSERT_EQ(near.x - 0x32000, spot.x);
  ASSERT_EQ(near.y, spot.y);
  ASSERT_EQ(near.z, spot.z);
}

UTEST(coop, with_no_spawn_spot_player_two_starts_beside_player_one) {
  vec spot;

  spot = CoopPlayerTwoSpawn(spots, 2, LID_BOULDERDASH, boulders_spot, FloorEverywhere);
  ASSERT_EQ(CoopSpawnBeside(boulders_spot, FloorEverywhere).x, spot.x);
}

UTEST(coop, each_player_slot_has_its_player_index) {
  gool_object slots[GOOL_PLAYER_COUNT];
  int idx;

  UsePlayerSlots(slots);
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++)
    ASSERT_EQ(idx, CoopPlayerIndex(&slots[idx]));
}

UTEST(coop, an_object_outside_the_player_slots_is_not_a_player) {
  gool_object slots[GOOL_PLAYER_COUNT], other;

  UsePlayerSlots(slots);
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopPlayerIndex(&other));
}

UTEST(coop, a_player_is_not_in_play_while_their_slot_is_empty) {
  gool_object slots[GOOL_PLAYER_COUNT];

  UsePlayerSlots(slots);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_FALSE(CoopPlayerInPlay(COOP_PLAYER_TWO));
}

UTEST(coop, a_player_is_in_play_while_their_slot_is_in_use) {
  gool_object slots[GOOL_PLAYER_COUNT];

  UsePlayerSlots(slots);
  slots[COOP_PLAYER_TWO].handle.type = 1;
  ASSERT_TRUE(CoopPlayerInPlay(COOP_PLAYER_TWO));
}

UTEST(coop, each_player_has_a_tween_slot_past_the_objects) {
  int idx;

  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++)
    ASSERT_EQ(GOOL_OBJECT_COUNT + idx, CoopPlayerTweenSlot(idx));
}

UTEST(coop, the_last_players_tween_slot_is_before_the_cameras) {
  ASSERT_LT(CoopPlayerTweenSlot(GOOL_PLAYER_COUNT-1), TWEEN_CAMERA_SLOT);
}

UTEST(coop, every_player_takes_the_zone_player_colours) {
  gool_object slots[GOOL_PLAYER_COUNT];
  zone_header header;
  gool_colors *colors;
  int idx;

  UsePlayerSlots(slots);
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    colors = CoopZoneColors(&slots[idx], &header);
    ASSERT_TRUE(&header.player_colors == colors);
  }
}

UTEST(coop, other_objects_take_the_zone_object_colours) {
  gool_object slots[GOOL_PLAYER_COUNT], other;
  zone_header header;

  UsePlayerSlots(slots);
  ASSERT_TRUE(&header.object_colors == CoopZoneColors(&other, &header));
}

UTEST(coop, other_objects_read_pad_one) {
  gool_object slots[GOOL_PLAYER_COUNT], other;

  UsePlayerSlots(slots);
  ASSERT_EQ(0, CoopObjectPadPort(&other));
}

/* both players in play, hud is a counter in the hud's list, and only player two
   holds triangle */
static void PlayerTwoHoldsTriangle(gool_object *slots, gool_object *hud) {
  UsePlayerSlots(slots);
  slots[0].handle.type = 1;
  slots[COOP_PLAYER_TWO].handle.type = 1;
  hud->handle.subtype = GOOL_OBJECT_SUBTYPE;
  hud->parent = reinterpret_cast<gool_object*>(&handles[HUD_HANDLE]);
  memset(pads, 0, sizeof(pads));
  pads[COOP_PLAYER_TWO].held = PAD_TRIANGLE;
}

UTEST(coop, the_hud_sees_a_button_player_two_holds) {
  gool_object slots[GOOL_PLAYER_COUNT], hud;

  PlayerTwoHoldsTriangle(slots, &hud);
  ASSERT_EQ(PAD_TRIANGLE, CoopObjectPad(&hud).held);
}

UTEST(coop, a_part_of_a_hud_counter_sees_a_button_player_two_holds) {
  gool_object slots[GOOL_PLAYER_COUNT], hud, digits;

  PlayerTwoHoldsTriangle(slots, &hud);
  digits.handle.subtype = GOOL_OBJECT_SUBTYPE;
  digits.parent = &hud;
  ASSERT_EQ(PAD_TRIANGLE, CoopObjectPad(&digits).held);
}

UTEST(coop, the_hud_sees_a_button_player_two_taps) {
  gool_object slots[GOOL_PLAYER_COUNT], hud;

  PlayerTwoHoldsTriangle(slots, &hud);
  pads[COOP_PLAYER_TWO].tapped = PAD_TRIANGLE;
  ASSERT_EQ(PAD_TRIANGLE, CoopObjectPad(&hud).tapped);
}

UTEST(coop, the_hud_remembers_player_twos_button_on_the_frames_before) {
  gool_object slots[GOOL_PLAYER_COUNT], hud;
  pad seen;

  PlayerTwoHoldsTriangle(slots, &hud);
  pads[COOP_PLAYER_TWO].held_prev = PAD_TRIANGLE;
  pads[COOP_PLAYER_TWO].tapped_prev = PAD_CROSS;
  pads[COOP_PLAYER_TWO].held_prev2 = PAD_CIRCLE;
  seen = CoopObjectPad(&hud);
  ASSERT_EQ(PAD_TRIANGLE, seen.held_prev);
  ASSERT_EQ(PAD_CROSS, seen.tapped_prev);
  ASSERT_EQ(PAD_CIRCLE, seen.held_prev2);
}

#define ENEMY_HANDLE 4 /* the list the game puts enemies in */

UTEST(coop, an_object_in_another_list_is_not_on_the_hud) {
  gool_object enemy;

  enemy.handle.subtype = GOOL_OBJECT_SUBTYPE;
  enemy.parent = reinterpret_cast<gool_object*>(&handles[ENEMY_HANDLE]);
  ASSERT_FALSE(CoopObjectIsOnHud(&enemy));
}

UTEST(coop, the_hud_ignores_the_pad_of_a_player_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], hud;

  PlayerTwoHoldsTriangle(slots, &hud);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_EQ(0, CoopObjectPad(&hud).held);
}

UTEST(coop, other_objects_dont_see_player_twos_buttons) {
  gool_object slots[GOOL_PLAYER_COUNT], hud, other;

  PlayerTwoHoldsTriangle(slots, &hud);
  other.parent = 0;
  ASSERT_EQ(0, CoopObjectPad(&other).held);
}

#define BOX_WIDTH 0x19000

/* both players in play, at x one and two, neither dying */
static void PlacePlayersAcross(gool_object *slots, int32_t one, int32_t two) {
  memset(slots, 0, sizeof(gool_object) * GOOL_PLAYER_COUNT);
  UsePlayerSlots(slots);
  slots[COOP_PLAYER_ONE].handle.type = 1;
  slots[COOP_PLAYER_ONE].trans = (vec){ one, 0, 0 };
  slots[COOP_PLAYER_TWO].handle.type = 1;
  slots[COOP_PLAYER_TWO].trans = (vec){ two, 0, 0 };
}

/* player one at the origin, player two a box to the right */
static void PlacePlayersABoxApart(gool_object *slots) {
  PlacePlayersAcross(slots, 0, BOX_WIDTH);
}

UTEST(coop, the_nearest_player_is_player_two_beside_him) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_two = { 0x20000, 0, 0 };

  PlacePlayersABoxApart(slots);
  ASSERT_TRUE(&slots[COOP_PLAYER_TWO] == CoopNearestPlayer(&beside_two));
}

UTEST(coop, the_nearest_player_is_player_one_beside_him) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_one = { -0x8000, 0, 0 };

  PlacePlayersABoxApart(slots);
  ASSERT_TRUE(&slots[0] == CoopNearestPlayer(&beside_one));
}

UTEST(coop, a_player_out_of_play_is_never_the_nearest) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_two = { 0x20000, 0, 0 };

  PlacePlayersABoxApart(slots);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_TRUE(&slots[0] == CoopNearestPlayer(&beside_two));
}

UTEST(coop, the_nearest_player_is_player_one_when_no_one_is_in_play) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_two = { 0x20000, 0, 0 };

  PlacePlayersABoxApart(slots);
  slots[0].handle.type = 0;
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_TRUE(&slots[0] == CoopNearestPlayer(&beside_two));
}

UTEST(coop, an_object_after_player_one_turns_to_a_nearer_player_two) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;

  PlacePlayersABoxApart(slots);
  enemy.trans = (vec){ 0x20000, 0, 0 };
  enemy.player = &slots[0];
  CoopAimAtAPlayer(&enemy);
  ASSERT_TRUE(&slots[COOP_PLAYER_TWO] == enemy.player);
}

UTEST(coop, an_object_within_range_of_player_one_is_near_a_player) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  PlacePlayersABoxApart(slots);
  box.trans = (vec){ -COOP_NEAR_RANGE_XZ, 0, 0 };
  ASSERT_TRUE(CoopObjectNearAnyPlayer(&box));
}

UTEST(coop, an_object_within_range_of_only_player_two_is_near_a_player) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  PlacePlayersABoxApart(slots);
  box.trans = (vec){ BOX_WIDTH + COOP_NEAR_RANGE_XZ, 0, 0 };
  ASSERT_TRUE(CoopObjectNearAnyPlayer(&box));
}

UTEST(coop, an_object_out_of_range_of_every_player_is_near_no_one) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  PlacePlayersABoxApart(slots);
  box.trans = (vec){ 0, COOP_NEAR_RANGE_Y + 1, 0 };
  ASSERT_FALSE(CoopObjectNearAnyPlayer(&box));
}

UTEST(coop, an_object_near_no_one_has_its_bound_marked_invalid) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  PlacePlayersABoxApart(slots);
  box.trans = (vec){ 0, COOP_NEAR_RANGE_Y + 1, 0 };
  box.status_a = 0;
  CoopObjectNearAnyPlayer(&box);
  ASSERT_TRUE(box.status_a & GOOL_FLAG_LBOUND_INVALID);
}

UTEST(coop, an_object_near_only_player_two_keeps_its_bound_valid) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  PlacePlayersABoxApart(slots);
  box.trans = (vec){ BOX_WIDTH + COOP_NEAR_RANGE_XZ, 0, 0 };
  box.status_a = 0;
  CoopObjectNearAnyPlayer(&box);
  ASSERT_FALSE(box.status_a & GOOL_FLAG_LBOUND_INVALID);
}

/* both players in play and drawn on frame 5 */
static void DrawBothPlayers(gool_object *slots) {
  PlacePlayersABoxApart(slots);
  slots[0].anim_stamp = 5;
  slots[COOP_PLAYER_TWO].anim_stamp = 5;
}

UTEST(coop, an_object_drawn_the_same_frame_as_a_player_can_touch_them) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  DrawBothPlayers(slots);
  box.anim_stamp = 5;
  ASSERT_TRUE(CoopObjectCanTouchPlayer(&box, COOP_PLAYER_TWO));
}

UTEST(coop, an_object_drawn_on_another_frame_cant_touch_a_player) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  DrawBothPlayers(slots);
  box.anim_stamp = 4;
  ASSERT_FALSE(CoopObjectCanTouchPlayer(&box, COOP_PLAYER_TWO));
}

UTEST(coop, an_object_cant_touch_a_player_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], box;

  DrawBothPlayers(slots);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  box.anim_stamp = 5;
  ASSERT_FALSE(CoopObjectCanTouchPlayer(&box, COOP_PLAYER_TWO));
}

UTEST(coop, the_players_cant_touch_each_other) {
  gool_object slots[GOOL_PLAYER_COUNT];

  DrawBothPlayers(slots);
  ASSERT_FALSE(CoopObjectCanTouchPlayer(&slots[0], COOP_PLAYER_TWO));
}

UTEST(coop, an_object_whose_player_link_isnt_a_player_keeps_it) {
  gool_object slots[GOOL_PLAYER_COUNT], fruit, target;

  PlacePlayersABoxApart(slots);
  fruit.trans = (vec){ 0x20000, 0, 0 };
  fruit.player = &target;
  CoopAimAtAPlayer(&fruit);
  ASSERT_TRUE(&target == fruit.player);
}

/* his own death script would save where he died as everyone's checkpoint */
UTEST(coop, player_two_doesnt_save_the_level_state) {
  gool_object slots[GOOL_PLAYER_COUNT];

  UsePlayerSlots(slots);
  ASSERT_FALSE(CoopMaySaveLevelState(&slots[COOP_PLAYER_TWO]));
}

UTEST(coop, player_one_saves_the_level_state) {
  gool_object slots[GOOL_PLAYER_COUNT];

  UsePlayerSlots(slots);
  ASSERT_TRUE(CoopMaySaveLevelState(&slots[0]));
}

UTEST(coop, other_objects_save_the_level_state) {
  gool_object slots[GOOL_PLAYER_COUNT], checkpoint;

  UsePlayerSlots(slots);
  ASSERT_TRUE(CoopMaySaveLevelState(&checkpoint));
}

#define FAR_AHEAD        0x80000 /* how far apart the two players are */
#define FRAMES_TO_SETTLE 200     /* more than enough: FAR_AHEAD eases out in about 85 */

/* the aim the frame the camera, settled on a player at from, changes to one at to */
static vec AimAfterChange(vec from, vec to) {
  coop_camera camera = { 0 };
  gool_object before, after;

  before.trans = from;
  after.trans = to;
  CoopCameraStep(&camera, &before);
  return CoopCameraStep(&camera, &after);
}

UTEST(coop, the_camera_aims_at_the_first_player_it_follows_at_once) {
  coop_camera camera = { 0 };
  gool_object player;
  vec aim;

  player.trans = (vec){ 0x12345, 0x6789, -0x4000 };
  aim = CoopCameraStep(&camera, &player);
  ASSERT_EQ(player.trans.x, aim.x);
  ASSERT_EQ(player.trans.y, aim.y);
  ASSERT_EQ(player.trans.z, aim.z);
}

UTEST(coop, the_camera_stays_on_a_player_who_moves) {
  coop_camera camera = { 0 };
  gool_object player;
  vec aim;

  player.trans = (vec){ 0x12345, 0x6789, -0x4000 };
  CoopCameraStep(&camera, &player);
  player.trans = (vec){ 0x20000, 0x7000, -0x9000 };
  aim = CoopCameraStep(&camera, &player);
  ASSERT_EQ(player.trans.x, aim.x);
  ASSERT_EQ(player.trans.y, aim.y);
  ASSERT_EQ(player.trans.z, aim.z);
}

UTEST(coop, the_frame_its_player_changes_the_camera_moves_an_eighth_of_the_way_across) {
  vec from = { 0x10000, 0, 0 }, to = { 0x10000 + FAR_AHEAD, 0, 0 };

  ASSERT_EQ(from.x + FAR_AHEAD / COOP_CAMERA_EASE, AimAfterChange(from, to).x);
}

UTEST(coop, the_frame_its_player_changes_the_camera_moves_an_eighth_of_the_way_down) {
  vec from = { 0, 0x10000 + FAR_AHEAD, 0 }, to = { 0, 0x10000, 0 };

  ASSERT_EQ(from.y - FAR_AHEAD / COOP_CAMERA_EASE, AimAfterChange(from, to).y);
}

UTEST(coop, the_frame_its_player_changes_the_camera_moves_an_eighth_of_the_way_in) {
  vec from = { 0, 0, 0x10000 }, to = { 0, 0, 0x10000 + FAR_AHEAD };

  ASSERT_EQ(from.z + FAR_AHEAD / COOP_CAMERA_EASE, AimAfterChange(from, to).z);
}

UTEST(coop, the_camera_closes_an_eighth_of_what_is_left_each_frame) {
  coop_camera camera = { 0 };
  gool_object before, after;
  int32_t left;
  vec aim;

  before.trans = (vec){ 0x10000, 0, 0 };
  after.trans = (vec){ 0x10000 + FAR_AHEAD, 0, 0 };
  CoopCameraStep(&camera, &before);
  CoopCameraStep(&camera, &after);
  aim = CoopCameraStep(&camera, &after);
  left = FAR_AHEAD - FAR_AHEAD / COOP_CAMERA_EASE; /* after the first frame */
  left -= left / COOP_CAMERA_EASE;
  ASSERT_EQ(after.trans.x - left, aim.x);
}

UTEST(coop, the_camera_reaches_the_player_it_changed_to) {
  coop_camera camera = { 0 };
  gool_object before, after;
  vec aim;
  int frame;

  before.trans = (vec){ 0x10000, 0, 0 };
  after.trans = (vec){ 0x10000 + FAR_AHEAD, 0, 0 };
  CoopCameraStep(&camera, &before);
  for (frame=0;frame<FRAMES_TO_SETTLE;frame++)
    aim = CoopCameraStep(&camera, &after);
  ASSERT_EQ(after.trans.x, aim.x);
}

UTEST(coop, a_lag_too_small_to_ease_is_closed_at_once) {
  vec from = { 0x10000, 0, 0 }, to = { 0x10000 + COOP_CAMERA_EASE - 1, 0, 0 };

  ASSERT_EQ(to.x, AimAfterChange(from, to).x);
}

UTEST(coop, the_smallest_lag_that_eases_closes_by_one) {
  vec from = { 0x10000, 0, 0 }, to = { 0x10000 + COOP_CAMERA_EASE, 0, 0 };

  ASSERT_EQ(from.x + 1, AimAfterChange(from, to).x);
}

UTEST(coop, a_change_mid_ease_starts_from_where_the_camera_aimed) {
  coop_camera camera = { 0 };
  gool_object one, two;
  int32_t left;
  vec mid, aim;

  one.trans = (vec){ 0x10000, 0, 0 };
  two.trans = (vec){ 0x10000 + FAR_AHEAD, 0, 0 };
  CoopCameraStep(&camera, &one);
  mid = CoopCameraStep(&camera, &two); /* an eighth of the way to player two */
  aim = CoopCameraStep(&camera, &one);
  left = mid.x - one.trans.x;
  ASSERT_EQ(one.trans.x + left - left / COOP_CAMERA_EASE, aim.x);
}

UTEST(coop, a_reset_camera_aims_straight_at_the_player_it_follows) {
  coop_camera camera = { 0 };
  gool_object before, after, placed;
  vec aim;

  before.trans = (vec){ 0x10000, 0, 0 };
  after.trans = (vec){ 0x10000 + FAR_AHEAD, 0, 0 };
  placed.trans = (vec){ 0x1000, 0x2000, 0x3000 };
  CoopCameraStep(&camera, &before);
  CoopCameraStep(&camera, &after); /* mid-ease */
  CoopCameraReset(&camera);
  aim = CoopCameraStep(&camera, &placed);
  ASSERT_EQ(placed.trans.x, aim.x);
}

UTEST(coop, with_one_player_the_camera_follows_player_one) {
  coop_camera camera = { 0 };
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_two = { 0x20000, 0, 0 };

  PlacePlayersABoxApart(slots);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  CoopCameraAim(&camera, &beside_two);
  ASSERT_TRUE(&slots[0] == camera.followed);
}

UTEST(coop, with_one_player_the_camera_aims_at_player_one_at_once) {
  coop_camera camera = { 0 };
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_one = { -0x8000, 0, 0 }, beside_two = { 0x20000, 0, 0 };
  vec aim;

  PlacePlayersABoxApart(slots);
  slots[0].trans.x = -0x4000;
  CoopCameraAim(&camera, &beside_one);
  CoopCameraAim(&camera, &beside_two); /* easing over to player two */
  slots[COOP_PLAYER_TWO].handle.type = 0;
  aim = CoopCameraAim(&camera, &beside_two);
  ASSERT_EQ(slots[0].trans.x, aim.x);
}

UTEST(coop, with_two_players_the_camera_follows_the_one_nearest_it) {
  coop_camera camera = { 0 };
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_two = { 0x20000, 0, 0 };

  PlacePlayersABoxApart(slots);
  CoopCameraAim(&camera, &beside_two);
  ASSERT_TRUE(&slots[COOP_PLAYER_TWO] == camera.followed);
}

UTEST(coop, with_two_players_the_camera_eases_over_when_the_nearest_changes) {
  coop_camera camera = { 0 };
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_one = { -0x8000, 0, 0 }, beside_two = { 0x20000, 0, 0 };
  vec aim;

  PlacePlayersABoxApart(slots);
  CoopCameraAim(&camera, &beside_one);
  aim = CoopCameraAim(&camera, &beside_two);
  ASSERT_EQ(slots[COOP_PLAYER_TWO].trans.x / COOP_CAMERA_EASE, aim.x);
}

UTEST(coop, a_frame_with_one_player_ends_the_ease_for_when_two_play_again) {
  coop_camera camera = { 0 };
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_one = { -0x8000, 0, 0 }, beside_two = { 0x20000, 0, 0 };
  vec aim;

  PlacePlayersABoxApart(slots);
  CoopCameraAim(&camera, &beside_two);
  CoopCameraAim(&camera, &beside_one); /* easing over to player one */
  slots[COOP_PLAYER_TWO].handle.type = 0;
  CoopCameraAim(&camera, &beside_one);
  slots[COOP_PLAYER_TWO].handle.type = 1;
  aim = CoopCameraAim(&camera, &beside_one);
  ASSERT_EQ(slots[0].trans.x, aim.x);
}

UTEST(coop, the_camera_eases_from_player_one_to_a_player_two_who_joins_nearer_it) {
  coop_camera camera = { 0 };
  gool_object slots[GOOL_PLAYER_COUNT];
  vec beside_two = { 0x20000, 0, 0 };
  int32_t apart;
  vec aim;

  PlacePlayersABoxApart(slots);
  slots[0].trans.x = -0x4000;
  slots[COOP_PLAYER_TWO].handle.type = 0;
  CoopCameraAim(&camera, &beside_two);
  slots[COOP_PLAYER_TWO].handle.type = 1;
  aim = CoopCameraAim(&camera, &beside_two);
  apart = slots[COOP_PLAYER_TWO].trans.x - slots[0].trans.x;
  ASSERT_EQ(slots[0].trans.x + apart / COOP_CAMERA_EASE, aim.x);
}

/* both players in play, neither dying */
static void BothPlaying(gool_object *slots) {
  memset(slots, 0, sizeof(gool_object)*GOOL_PLAYER_COUNT);
  UsePlayerSlots(slots);
  slots[0].handle.type = 1;
  slots[COOP_PLAYER_TWO].handle.type = 1;
}

UTEST(coop, one_dies_while_another_plays_when_one_players_state_is_a_dying_one) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  slots[COOP_PLAYER_TWO].state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_TRUE(CoopOneDiesWhileAnotherPlays());
}

UTEST(coop, no_one_dies_while_one_rides_an_end_pad_and_another_plays) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  slots[COOP_PLAYER_TWO].state = COOP_END_PAD_STATE;
  slots[COOP_PLAYER_TWO].state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopOneDiesWhileAnotherPlays());
}

UTEST(coop, no_one_dies_while_both_play) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  ASSERT_FALSE(CoopOneDiesWhileAnotherPlays());
}

UTEST(coop, no_one_plays_on_while_both_are_dying) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  slots[0].state_flags = COOP_DYING_STATE_FLAG;
  slots[COOP_PLAYER_TWO].state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopOneDiesWhileAnotherPlays());
}

UTEST(coop, no_one_plays_on_while_the_only_player_in_play_is_dying) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  slots[0].state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopOneDiesWhileAnotherPlays());
}

#define LEVEL_VIEW 0xFFFF  /* the level, its objects and the camera */
#define DEATH_VIEW 0x5C73C /* a dying crash on black */

UTEST(coop, the_display_flags_show_as_set_while_no_one_dies) {
  coop_view view = { 0 };

  ASSERT_EQ((uint32_t)LEVEL_VIEW, CoopViewFlags(&view, LEVEL_VIEW, 0));
}

UTEST(coop, the_level_stays_in_view_while_one_dies_and_another_plays) {
  coop_view view = { 0 };

  CoopViewFlags(&view, LEVEL_VIEW, 0);
  ASSERT_EQ((uint32_t)LEVEL_VIEW, CoopViewFlags(&view, DEATH_VIEW, 1));
}

UTEST(coop, the_death_view_shows_once_no_one_plays_on) {
  coop_view view = { 0 };

  CoopViewFlags(&view, LEVEL_VIEW, 0);
  CoopViewFlags(&view, DEATH_VIEW, 1);
  ASSERT_EQ((uint32_t)DEATH_VIEW, CoopViewFlags(&view, DEATH_VIEW, 0));
}

#define NOT_IN_POOL -1 /* a slot outside the object pool: a player's */

UTEST(coop, no_object_has_a_spinner_once_cleared) {
  coop_spinners spinners;

  CoopSpinnersClear(&spinners);
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopSpinnerOf(&spinners, 0));
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopSpinnerOf(&spinners, GOOL_OBJECT_COUNT-1));
}

UTEST(coop, an_object_outside_the_pool_has_no_spinner) {
  coop_spinners spinners;

  CoopSpinnersClear(&spinners);
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopSpinnerOf(&spinners, NOT_IN_POOL));
}

UTEST(coop, a_forgotten_slot_has_no_spinner) {
  coop_spinners spinners;

  CoopSpinnersClear(&spinners);
  spinners.spinner[3] = COOP_PLAYER_TWO;
  CoopForgetSpinner(&spinners, 3);
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopSpinnerOf(&spinners, 3));
}

#define UNTOUCHED 0x5AFE

/* the spinners with memory either side, to show a slot outside the pool isn't written */
typedef struct {
  int before;
  coop_spinners spinners;
  int after;
} guarded_spinners;

static void ClearGuarded(guarded_spinners *guarded) {
  guarded->before = UNTOUCHED;
  guarded->after = UNTOUCHED;
  CoopSpinnersClear(&guarded->spinners);
}

UTEST(coop, forgetting_a_slot_before_the_pool_writes_nothing) {
  guarded_spinners guarded;

  ClearGuarded(&guarded);
  CoopForgetSpinner(&guarded.spinners, NOT_IN_POOL);
  ASSERT_EQ(UNTOUCHED, guarded.before);
}

UTEST(coop, forgetting_a_slot_past_the_pool_writes_nothing) {
  guarded_spinners guarded;

  ClearGuarded(&guarded);
  CoopForgetSpinner(&guarded.spinners, GOOL_OBJECT_COUNT);
  ASSERT_EQ(UNTOUCHED, guarded.after);
}

#define ENEMY_SLOT 3

UTEST(coop, an_enemy_keeps_the_player_whose_spin_it_took) {
  gool_object slots[GOOL_PLAYER_COUNT];
  coop_spinners spinners;

  BothPlaying(slots);
  CoopSpinnersClear(&spinners);
  CoopKeepSpinner(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_TWO],
    GOOL_EVENT_SPIN_HIT, FLING_ENEMY, 1);
  ASSERT_EQ(COOP_PLAYER_TWO, CoopSpinnerOf(&spinners, ENEMY_SLOT));
}

/* both spin it at once: the one it flies off from is kept */
UTEST(coop, a_spin_the_enemy_didnt_take_leaves_its_spinner) {
  gool_object slots[GOOL_PLAYER_COUNT];
  coop_spinners spinners;

  BothPlaying(slots);
  CoopSpinnersClear(&spinners);
  CoopKeepSpinner(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_ONE],
    GOOL_EVENT_SPIN_HIT, FLING_ENEMY, 1);
  CoopKeepSpinner(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_TWO],
    GOOL_EVENT_SPIN_HIT, FLING_ENEMY, 0);
  ASSERT_EQ(COOP_PLAYER_ONE, CoopSpinnerOf(&spinners, ENEMY_SLOT));
}

UTEST(coop, a_spun_player_keeps_no_spinner) {
  gool_object slots[GOOL_PLAYER_COUNT];
  guarded_spinners guarded;

  BothPlaying(slots);
  ClearGuarded(&guarded);
  CoopKeepSpinner(&guarded.spinners, NOT_IN_POOL, &slots[COOP_PLAYER_TWO],
    GOOL_EVENT_SPIN_HIT, FLING_ENEMY, 1);
  ASSERT_EQ(UNTOUCHED, guarded.before);
}

UTEST(coop, a_spun_box_keeps_no_spinner) {
  gool_object slots[GOOL_PLAYER_COUNT];
  coop_spinners spinners;

  BothPlaying(slots);
  CoopSpinnersClear(&spinners);
  CoopKeepSpinner(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_TWO],
    GOOL_EVENT_SPIN_HIT, FLING_BOX, 1);
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopSpinnerOf(&spinners, ENEMY_SLOT));
}

UTEST(coop, an_enemy_a_player_jumped_on_keeps_no_spinner) {
  gool_object slots[GOOL_PLAYER_COUNT];
  coop_spinners spinners;

  BothPlaying(slots);
  CoopSpinnersClear(&spinners);
  CoopKeepSpinner(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_TWO],
    GOOL_EVENT_JUMPED_ON, FLING_ENEMY, 1);
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopSpinnerOf(&spinners, ENEMY_SLOT));
}

UTEST(coop, an_enemy_spun_by_something_other_than_a_player_keeps_no_spinner) {
  gool_object slots[GOOL_PLAYER_COUNT], other;
  coop_spinners spinners;

  BothPlaying(slots);
  CoopSpinnersClear(&spinners);
  CoopKeepSpinner(&spinners, ENEMY_SLOT, &other, GOOL_EVENT_SPIN_HIT, FLING_ENEMY, 1);
  ASSERT_EQ(COOP_NOT_A_PLAYER, CoopSpinnerOf(&spinners, ENEMY_SLOT));
}

UTEST(coop, a_player_takes_a_hit) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  ASSERT_TRUE(CoopPlayerTakesHit(&slots[COOP_PLAYER_TWO]));
}

UTEST(coop, a_dying_player_takes_no_hit) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  slots[COOP_PLAYER_TWO].state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopPlayerTakesHit(&slots[COOP_PLAYER_TWO]));
}

UTEST(coop, an_invincible_player_takes_no_hit) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  slots[COOP_PLAYER_TWO].invincibility_state = COOP_INVINCIBLE_STATE_FIRST;
  ASSERT_FALSE(CoopPlayerTakesHit(&slots[COOP_PLAYER_TWO]));
}

UTEST(coop, a_hit_proof_player_takes_no_hit) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  slots[COOP_PLAYER_TWO].status_c = COOP_HIT_PROOF_STATUS;
  ASSERT_FALSE(CoopPlayerTakesHit(&slots[COOP_PLAYER_TWO]));
}

#define FRIENDLY_FIRE 1
#define NO_FRIENDLY_FIRE 0

/* both playing, player one at the enemy's spot and player two a box along x; enemy spun by player one */
static void FlungFromPlayerOne(gool_object *slots, coop_spinners *spinners,
  gool_object *enemy) {
  BothPlaying(slots);
  slots[COOP_PLAYER_TWO].trans.x = BOX_WIDTH;
  memset(enemy, 0, sizeof(gool_object));
  CoopSpinnersClear(spinners);
  spinners->spinner[ENEMY_SLOT] = COOP_PLAYER_ONE;
}

UTEST(coop, a_flung_enemy_goes_for_the_other_player_nearer_than_what_it_found) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  ASSERT_EQ(&slots[COOP_PLAYER_TWO],
    CoopFlungTarget(FRIENDLY_FIRE, &spinners, ENEMY_SLOT, &enemy, 2*BOX_WIDTH));
}

UTEST(coop, a_flung_enemy_goes_for_no_player_without_friendly_fire) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  ASSERT_TRUE(CoopFlungTarget(NO_FRIENDLY_FIRE, &spinners, ENEMY_SLOT,
    &enemy, 2*BOX_WIDTH) == 0);
}

UTEST(coop, a_flung_enemy_keeps_what_it_found_as_near_as_the_other_player) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  ASSERT_TRUE(CoopFlungTarget(FRIENDLY_FIRE, &spinners, ENEMY_SLOT,
    &enemy, BOX_WIDTH) == 0);
}

UTEST(coop, a_flung_enemy_never_goes_for_its_spinner) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  slots[COOP_PLAYER_TWO].trans.x = 5*BOX_WIDTH;
  ASSERT_TRUE(CoopFlungTarget(FRIENDLY_FIRE, &spinners, ENEMY_SLOT,
    &enemy, 2*BOX_WIDTH) == 0);
}

UTEST(coop, a_flung_enemy_doesnt_go_for_another_player_who_wouldnt_take_the_hit) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  slots[COOP_PLAYER_TWO].state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_TRUE(CoopFlungTarget(FRIENDLY_FIRE, &spinners, ENEMY_SLOT,
    &enemy, 2*BOX_WIDTH) == 0);
}

UTEST(coop, a_flung_enemy_doesnt_go_for_another_player_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_TRUE(CoopFlungTarget(FRIENDLY_FIRE, &spinners, ENEMY_SLOT,
    &enemy, 2*BOX_WIDTH) == 0);
}

UTEST(coop, an_enemy_no_one_spun_goes_for_no_player) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  CoopForgetSpinner(&spinners, ENEMY_SLOT);
  ASSERT_TRUE(CoopFlungTarget(FRIENDLY_FIRE, &spinners, ENEMY_SLOT,
    &enemy, 2*BOX_WIDTH) == 0);
}

UTEST(coop, a_flung_enemys_fling_into_a_player_hits_him) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  ASSERT_EQ((uint32_t)GOOL_EVENT_HIT,
    CoopFlungEventFor(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_TWO], GOOL_EVENT_FLING));
}

UTEST(coop, a_flung_enemys_fling_into_a_box_breaks_it) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy, box;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  ASSERT_EQ((uint32_t)GOOL_EVENT_FLING,
    CoopFlungEventFor(&spinners, ENEMY_SLOT, &box, GOOL_EVENT_FLING));
}

UTEST(coop, a_flung_enemys_other_events_stay_as_sent) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  ASSERT_EQ((uint32_t)GOOL_EVENT_COMBO,
    CoopFlungEventFor(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_ONE], GOOL_EVENT_COMBO));
}

UTEST(coop, a_fling_from_an_enemy_no_one_spun_stays_a_fling) {
  gool_object slots[GOOL_PLAYER_COUNT], enemy;
  coop_spinners spinners;

  FlungFromPlayerOne(slots, &spinners, &enemy);
  CoopForgetSpinner(&spinners, ENEMY_SLOT);
  ASSERT_EQ((uint32_t)GOOL_EVENT_FLING,
    CoopFlungEventFor(&spinners, ENEMY_SLOT, &slots[COOP_PLAYER_TWO], GOOL_EVENT_FLING));
}

#define CAMERA_BACK 0x100000 /* how far behind the aim the camera is, along z */

/* how far across from the aim the camera frames, with the camera back behind it */
static int32_t ReachFrom(int32_t back) {
  return (int32_t)((int64_t)back * COOP_FRAME_REACH_PERCENT / 100);
}

UTEST(coop, the_camera_frames_the_middle_of_both_players) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec aim = { 0x14000, 0, 0 }, camera = { 0x14000, 0, CAMERA_BACK };

  PlacePlayersAcross(slots, 0x10000, 0x30000);
  ASSERT_EQ(0x20000, CoopFramedX(&aim, &camera));
}

UTEST(coop, the_camera_frames_no_further_right_of_its_aim_than_its_reach) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec aim = { 0, 0, 0 }, camera = { 0, 0, CAMERA_BACK };

  PlacePlayersAcross(slots, 0, 0x400000);
  ASSERT_EQ(ReachFrom(CAMERA_BACK), CoopFramedX(&aim, &camera));
}

UTEST(coop, the_camera_frames_no_further_left_of_its_aim_than_its_reach) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec aim = { 0, 0, 0 }, camera = { 0, 0, CAMERA_BACK };

  PlacePlayersAcross(slots, 0, -0x400000);
  ASSERT_EQ(-ReachFrom(CAMERA_BACK), CoopFramedX(&aim, &camera));
}

UTEST(coop, a_camera_further_back_frames_further_from_its_aim) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec aim = { 0, 0, 0 }, camera = { 0, 0, 2 * CAMERA_BACK };

  PlacePlayersAcross(slots, 0, 0x400000);
  ASSERT_EQ(ReachFrom(2 * CAMERA_BACK), CoopFramedX(&aim, &camera));
}

UTEST(coop, the_camera_frames_its_aim_with_player_two_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec aim = { 0x14000, 0, 0 }, camera = { 0x14000, 0, CAMERA_BACK };

  PlacePlayersAcross(slots, 0x10000, 0x30000);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_EQ(0x14000, CoopFramedX(&aim, &camera));
}

UTEST(coop, the_camera_frames_its_aim_while_player_two_dies) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec aim = { 0x14000, 0, 0 }, camera = { 0x14000, 0, CAMERA_BACK };

  PlacePlayersAcross(slots, 0x10000, 0x30000);
  slots[COOP_PLAYER_TWO].state_flags |= COOP_DYING_STATE_FLAG;
  ASSERT_EQ(0x14000, CoopFramedX(&aim, &camera));
}

UTEST(coop, the_camera_frames_its_aim_while_player_one_dies) {
  gool_object slots[GOOL_PLAYER_COUNT];
  vec aim = { 0x14000, 0, 0 }, camera = { 0x14000, 0, CAMERA_BACK };

  PlacePlayersAcross(slots, 0x10000, 0x30000);
  slots[COOP_PLAYER_ONE].state_flags |= COOP_DYING_STATE_FLAG;
  ASSERT_EQ(0x14000, CoopFramedX(&aim, &camera));
}

/* both players in play, each in a zone of their own */
static void BothPlayInZones(gool_object *slots, entry *zones) {
  UsePlayerSlots(slots);
  slots[COOP_PLAYER_ONE].handle.type = 1;
  slots[COOP_PLAYER_TWO].handle.type = 1;
  slots[COOP_PLAYER_ONE].zone = &zones[COOP_PLAYER_ONE];
  slots[COOP_PLAYER_TWO].zone = &zones[COOP_PLAYER_TWO];
}

UTEST(coop, each_player_stands_in_their_own_zone_while_both_play) {
  gool_object slots[GOOL_PLAYER_COUNT];
  entry zones[GOOL_PLAYER_COUNT];
  int idx;

  BothPlayInZones(slots, zones);
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++)
    ASSERT_TRUE(&zones[idx] == CoopOwnZone(&slots[idx]));
}

UTEST(coop, a_new_zone_joins_the_end_of_the_list) {
  entry zones[2], *list[2] = { &zones[0] };

  ASSERT_EQ(2, CoopAddZone(list, 1, &zones[1]));
  ASSERT_TRUE(&zones[1] == list[1]);
}

UTEST(coop, a_zone_already_listed_is_listed_once) {
  entry zones[2], *list[2] = { &zones[0], &zones[1] };

  ASSERT_EQ(2, CoopAddZone(list, 2, &zones[0]));
}

UTEST(coop, each_player_stays_loaded_while_both_play) {
  gool_object slots[GOOL_PLAYER_COUNT];
  entry zones[GOOL_PLAYER_COUNT];
  int idx;

  BothPlayInZones(slots, zones);
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++)
    ASSERT_TRUE(CoopStaysLoaded(&slots[idx]));
}

UTEST(coop, other_objects_are_not_kept_loaded) {
  gool_object slots[GOOL_PLAYER_COUNT], other;
  entry zones[GOOL_PLAYER_COUNT];

  BothPlayInZones(slots, zones);
  ASSERT_FALSE(CoopStaysLoaded(&other));
}

UTEST(coop, player_one_alone_is_not_kept_loaded) {
  gool_object slots[GOOL_PLAYER_COUNT];
  entry zones[GOOL_PLAYER_COUNT];

  BothPlayInZones(slots, zones);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_FALSE(CoopStaysLoaded(&slots[COOP_PLAYER_ONE]));
}

/* both players in play, each wearing a mask run by the same program */
static void BothWearMasks(gool_object *slots, gool_object *masks, entry *program) {
  int idx;

  memset(slots, 0, sizeof(gool_object) * GOOL_PLAYER_COUNT);
  memset(masks, 0, sizeof(gool_object) * GOOL_PLAYER_COUNT);
  UsePlayerSlots(slots);
  program->eid = GOOL_AKU_AKU_EXEC_EID;
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    slots[idx].handle.type = 1;
    slots[idx].children = &masks[idx];
    masks[idx].parent = &slots[idx];
    masks[idx].global = program;
  }
}

UTEST(coop, an_object_for_player_one_reads_his_mask_for_player_twos) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT], box = { 0 };
  entry program;

  BothWearMasks(slots, masks, &program);
  box.player = &slots[COOP_PLAYER_ONE];
  ASSERT_TRUE(&masks[COOP_PLAYER_ONE] == CoopPlayersOwn(&box, &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, a_players_mask_reads_its_own_player_for_the_other_players) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  masks[COOP_PLAYER_ONE].player = &slots[COOP_PLAYER_TWO];
  ASSERT_TRUE(&masks[COOP_PLAYER_ONE]
    == CoopPlayersOwn(&masks[COOP_PLAYER_ONE], &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, an_object_reads_what_is_no_players_as_it_is) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT],
    box = { 0 }, boss = { 0 };
  entry program;

  BothWearMasks(slots, masks, &program);
  box.player = &slots[COOP_PLAYER_ONE];
  ASSERT_TRUE(&boss == CoopPlayersOwn(&box, &boss));
}

UTEST(coop, an_object_reads_a_mask_as_it_is_with_player_two_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT], box = { 0 };
  entry program;

  BothWearMasks(slots, masks, &program);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  box.player = &slots[COOP_PLAYER_ONE];
  ASSERT_TRUE(&masks[COOP_PLAYER_TWO] == CoopPlayersOwn(&box, &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, an_object_reads_a_mask_as_it_is_when_its_player_has_none) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT], box = { 0 };
  entry program;

  BothWearMasks(slots, masks, &program);
  slots[COOP_PLAYER_ONE].children = 0;
  box.player = &slots[COOP_PLAYER_ONE];
  ASSERT_TRUE(&masks[COOP_PLAYER_TWO] == CoopPlayersOwn(&box, &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, an_object_with_nothing_kept_reads_nothing) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT], box = { 0 };
  entry program;

  BothWearMasks(slots, masks, &program);
  box.player = &slots[COOP_PLAYER_ONE];
  ASSERT_TRUE(0 == CoopPlayersOwn(&box, 0));
}

UTEST(coop, an_object_acting_for_no_player_reads_a_mask_as_it_is) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT], box = { 0 };
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_TRUE(&masks[COOP_PLAYER_TWO] == CoopPlayersOwn(&box, &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, an_unlit_mask_turns_the_light_off_when_no_mask_holds_it) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_FALSE(CoopKeepsLight(0, &masks[COOP_PLAYER_TWO], 0));
}

UTEST(coop, an_unlit_mask_leaves_the_other_players_light_on) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_TRUE(CoopKeepsLight(&masks[COOP_PLAYER_ONE], &masks[COOP_PLAYER_TWO], 0));
}

UTEST(coop, a_lit_mask_turns_its_own_light_off) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_FALSE(CoopKeepsLight(&masks[COOP_PLAYER_ONE], &masks[COOP_PLAYER_ONE], 0));
}

UTEST(coop, a_mask_lighting_up_takes_the_light) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_FALSE(CoopKeepsLight(&masks[COOP_PLAYER_ONE], &masks[COOP_PLAYER_TWO],
    reinterpret_cast<uint32_t>(&masks[COOP_PLAYER_TWO])));
}

UTEST(coop, an_unlit_mask_turns_the_light_off_with_player_two_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_FALSE(CoopKeepsLight(&masks[COOP_PLAYER_ONE], &masks[COOP_PLAYER_TWO], 0));
}

UTEST(coop, an_object_of_no_players_turns_the_light_off) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT], level_object = { 0 };
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_FALSE(CoopKeepsLight(&masks[COOP_PLAYER_ONE], &level_object, 0));
}

UTEST(coop, the_dark_is_lit_around_the_lit_mask) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_TRUE(&masks[COOP_PLAYER_ONE]
    == CoopLightHolder(&masks[COOP_PLAYER_ONE], &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, the_dark_centres_on_the_kept_mask_while_unlit) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  ASSERT_TRUE(&masks[COOP_PLAYER_TWO] == CoopLightHolder(0, &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, the_dark_centres_on_the_kept_mask_with_player_two_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], masks[GOOL_PLAYER_COUNT];
  entry program;

  BothWearMasks(slots, masks, &program);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_TRUE(&masks[COOP_PLAYER_TWO]
    == CoopLightHolder(&masks[COOP_PLAYER_ONE], &masks[COOP_PLAYER_TWO]));
}

UTEST(coop, a_token_player_two_collects_goes_to_player_one) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  ASSERT_TRUE(&slots[COOP_PLAYER_ONE]
    == CoopTokenKeeper(GOOL_PICKUP_CODE, &slots[COOP_PLAYER_TWO], GOOL_EVENT_TOKEN));
}

UTEST(coop, a_fruit_player_two_collects_stays_his) {
  gool_object slots[GOOL_PLAYER_COUNT];
  uint32_t fruit_event = 0x2A00;

  BothPlaying(slots);
  ASSERT_TRUE(&slots[COOP_PLAYER_TWO]
    == CoopTokenKeeper(GOOL_PICKUP_CODE, &slots[COOP_PLAYER_TWO], fruit_event));
}

UTEST(coop, the_token_event_from_what_is_no_pickup_stays_player_twos) {
  gool_object slots[GOOL_PLAYER_COUNT];

  BothPlaying(slots);
  ASSERT_TRUE(&slots[COOP_PLAYER_TWO]
    == CoopTokenKeeper("PillC", &slots[COOP_PLAYER_TWO], GOOL_EVENT_TOKEN));
}

UTEST(coop, a_token_event_for_what_is_no_player_stays_with_it) {
  gool_object slots[GOOL_PLAYER_COUNT], box = { 0 };

  BothPlaying(slots);
  ASSERT_TRUE(&box == CoopTokenKeeper(GOOL_PICKUP_CODE, &box, GOOL_EVENT_TOKEN));
}

UTEST(coop, the_great_gates_slider_is_a_slider) {
  ASSERT_TRUE(CoopIsSlider(GOOL_SLIDER_CODE, GOOL_SLIDER_SUBTYPE));
}

UTEST(coop, the_great_gates_other_objects_are_no_slider) {
  ASSERT_FALSE(CoopIsSlider(GOOL_SLIDER_CODE, GOOL_SLIDER_SUBTYPE + 1));
}

UTEST(coop, another_codes_object_of_the_sliders_subtype_is_no_slider) {
  ASSERT_FALSE(CoopIsSlider(GOOL_PICKUP_CODE, GOOL_SLIDER_SUBTYPE));
}

static void EachSliderStandsOnTheOthersPlayer(gool_object *slots, gool_object *slider,
  gool_object *player_twos_slider) {
  PlacePlayersABoxApart(slots);
  memset(slider, 0, sizeof(gool_object));
  slider->handle.type = GOOL_OBJECT_HANDLE_TYPE;
  slider->parent = reinterpret_cast<gool_object*>(&handles[3]);
  slider->trans = slots[COOP_PLAYER_TWO].trans;
  memset(player_twos_slider, 0, sizeof(gool_object));
  player_twos_slider->handle.type = GOOL_OBJECT_HANDLE_TYPE;
  player_twos_slider->parent = slider;
  player_twos_slider->trans = slots[COOP_PLAYER_ONE].trans;
}

UTEST(coop, a_slider_the_level_spawned_carries_player_one_with_player_two_nearer) {
  gool_object slots[GOOL_PLAYER_COUNT], slider, player_twos_slider;

  EachSliderStandsOnTheOthersPlayer(slots, &slider, &player_twos_slider);
  CoopAimSliderAtOwnPlayer(&slider);
  ASSERT_TRUE(&slots[COOP_PLAYER_ONE] == slider.player);
}

UTEST(coop, player_twos_slider_carries_player_two_with_player_one_nearer) {
  gool_object slots[GOOL_PLAYER_COUNT], slider, player_twos_slider;

  EachSliderStandsOnTheOthersPlayer(slots, &slider, &player_twos_slider);
  CoopAimSliderAtOwnPlayer(&player_twos_slider);
  ASSERT_TRUE(&slots[COOP_PLAYER_TWO] == player_twos_slider.player);
}

UTEST(coop, player_twos_slider_idles_with_player_two_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], slider, player_twos_slider;

  EachSliderStandsOnTheOthersPlayer(slots, &slider, &player_twos_slider);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_TRUE(CoopSliderIdles(&player_twos_slider));
}

UTEST(coop, player_twos_slider_runs_with_player_two_in_play) {
  gool_object slots[GOOL_PLAYER_COUNT], slider, player_twos_slider;

  EachSliderStandsOnTheOthersPlayer(slots, &slider, &player_twos_slider);
  ASSERT_FALSE(CoopSliderIdles(&player_twos_slider));
}

UTEST(coop, a_slider_the_level_spawned_runs_with_player_two_out_of_play) {
  gool_object slots[GOOL_PLAYER_COUNT], slider, player_twos_slider;

  EachSliderStandsOnTheOthersPlayer(slots, &slider, &player_twos_slider);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  ASSERT_FALSE(CoopSliderIdles(&slider));
}

#define PLATFORM_X     0x40000
#define PLATFORM_Y     0x8000
#define PLATFORM_Z     -0x20000
#define PLAYER_ONE_Z   (PLATFORM_Z - BOX_WIDTH)
#define PLAYER_TWO_X   (PLATFORM_X + BOX_WIDTH)
#define STARTED_HEADING 0x200

/* on the platform: player one a box behind its middle (-z), player two a box to its right (+x) */
static void BothPlayersStandOn(gool_object *slots, gool_object *platform) {
  int idx;

  PlacePlayersABoxApart(slots);
  memset(platform, 0, sizeof(gool_object));
  platform->trans = (vec){ PLATFORM_X, PLATFORM_Y, PLATFORM_Z };
  slots[COOP_PLAYER_ONE].trans = (vec){ PLATFORM_X, PLATFORM_Y, PLAYER_ONE_Z };
  slots[COOP_PLAYER_TWO].trans = (vec){ PLAYER_TWO_X, PLATFORM_Y, PLATFORM_Z };
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    CoopNoteStoodOn(&slots[idx], platform);
    slots[idx].status_a = GOOL_FLAG_ATOP_OBJECT;
    slots[idx].target_rot.x = STARTED_HEADING;
  }
}

UTEST(coop, an_object_aims_at_the_player_standing_on_it_before_a_nearer_one) {
  gool_object slots[GOOL_PLAYER_COUNT], gem_platform;

  BothPlayersStandOn(slots, &gem_platform);
  CoopNoteStoodOn(&slots[COOP_PLAYER_ONE], 0);
  gem_platform.trans = slots[COOP_PLAYER_ONE].trans;
  gem_platform.player = &slots[COOP_PLAYER_ONE];
  CoopAimAtAPlayer(&gem_platform);
  ASSERT_TRUE(&slots[COOP_PLAYER_TWO] == gem_platform.player);
}

UTEST(coop, an_object_both_players_stand_on_aims_at_the_nearer_one) {
  gool_object slots[GOOL_PLAYER_COUNT], gem_platform;

  BothPlayersStandOn(slots, &gem_platform);
  gem_platform.trans = slots[COOP_PLAYER_ONE].trans;
  gem_platform.player = &slots[COOP_PLAYER_TWO];
  CoopAimAtAPlayer(&gem_platform);
  ASSERT_TRUE(&slots[COOP_PLAYER_ONE] == gem_platform.player);
}

#define CARRIED_X 0x1000
#define CARRIED_Y -0x800
#define CARRIED_Z 0x2400

static void ScriptCarries(gool_object *player, int32_t x, int32_t y, int32_t z) {
  player->trans.x += x;
  player->trans.y += y;
  player->trans.z += z;
  player->status_a |= GOOL_FLAG_GROUNDLAND;
}

static void PlatformCarriesPlayerOneBy(gool_object *platform, gool_object *slots,
  int32_t x, int32_t y, int32_t z) {
  coop_players_before before;

  CoopNotePlayers(platform, &before);
  ScriptCarries(&slots[COOP_PLAYER_ONE], x, y, z);
  CoopCarryRiders(platform, &before);
}

static void PlatformCarriesPlayerOne(gool_object *platform, gool_object *slots) {
  PlatformCarriesPlayerOneBy(platform, slots, CARRIED_X, CARRIED_Y, CARRIED_Z);
}

UTEST(coop, the_other_rider_moves_as_far_as_the_carried_player) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  PlatformCarriesPlayerOne(&platform, slots);
  ASSERT_EQ(PLAYER_TWO_X + CARRIED_X, slots[COOP_PLAYER_TWO].trans.x);
  ASSERT_EQ(PLATFORM_Y + CARRIED_Y, slots[COOP_PLAYER_TWO].trans.y);
  ASSERT_EQ(PLATFORM_Z + CARRIED_Z, slots[COOP_PLAYER_TWO].trans.z);
}

UTEST(coop, a_platform_moving_only_up_carries_the_other_rider_up) {
  gool_object slots[GOOL_PLAYER_COUNT], lift;

  BothPlayersStandOn(slots, &lift);
  PlatformCarriesPlayerOneBy(&lift, slots, 0, CARRIED_Y, 0);
  ASSERT_EQ(PLATFORM_Y + CARRIED_Y, slots[COOP_PLAYER_TWO].trans.y);
}

UTEST(coop, a_platform_moving_only_along_x_carries_the_other_rider_along) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  PlatformCarriesPlayerOneBy(&platform, slots, CARRIED_X, 0, 0);
  ASSERT_EQ(PLAYER_TWO_X + CARRIED_X, slots[COOP_PLAYER_TWO].trans.x);
}

UTEST(coop, a_platform_moving_only_along_z_carries_the_other_rider_along) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  PlatformCarriesPlayerOneBy(&platform, slots, 0, 0, CARRIED_Z);
  ASSERT_EQ(PLATFORM_Z + CARRIED_Z, slots[COOP_PLAYER_TWO].trans.z);
}

UTEST(coop, the_other_rider_gets_the_status_the_carried_player_was_given) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  PlatformCarriesPlayerOne(&platform, slots);
  ASSERT_TRUE(slots[COOP_PLAYER_TWO].status_a & GOOL_FLAG_GROUNDLAND);
}

UTEST(coop, the_other_rider_gets_no_status_the_carried_player_had_before) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  slots[COOP_PLAYER_ONE].status_a |= GOOL_FLAG_FIRST_FRAME;
  PlatformCarriesPlayerOne(&platform, slots);
  ASSERT_FALSE(slots[COOP_PLAYER_TWO].status_a & GOOL_FLAG_FIRST_FRAME);
}

UTEST(coop, a_rider_the_script_carried_too_ends_where_it_put_him) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;
  coop_players_before before;

  BothPlayersStandOn(slots, &platform);
  CoopNotePlayers(&platform, &before);
  ScriptCarries(&slots[COOP_PLAYER_ONE], CARRIED_X, CARRIED_Y, CARRIED_Z);
  ScriptCarries(&slots[COOP_PLAYER_TWO], CARRIED_X, CARRIED_Y, CARRIED_Z);
  CoopCarryRiders(&platform, &before);
  ASSERT_EQ(PLAYER_TWO_X + CARRIED_X, slots[COOP_PLAYER_TWO].trans.x);
}

UTEST(coop, a_rider_another_object_touches_is_carried) {
  gool_object slots[GOOL_PLAYER_COUNT], platform, fruit;

  BothPlayersStandOn(slots, &platform);
  slots[COOP_PLAYER_TWO].collider = &fruit;
  PlatformCarriesPlayerOne(&platform, slots);
  ASSERT_EQ(PLAYER_TWO_X + CARRIED_X, slots[COOP_PLAYER_TWO].trans.x);
}

UTEST(coop, a_player_standing_on_something_else_is_not_carried) {
  gool_object slots[GOOL_PLAYER_COUNT], platform, box;

  BothPlayersStandOn(slots, &platform);
  CoopNoteStoodOn(&slots[COOP_PLAYER_TWO], &box);
  PlatformCarriesPlayerOne(&platform, slots);
  ASSERT_EQ(PLAYER_TWO_X, slots[COOP_PLAYER_TWO].trans.x);
}

UTEST(coop, a_player_touching_the_platform_from_its_side_is_not_carried) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  slots[COOP_PLAYER_TWO].status_a = 0;
  PlatformCarriesPlayerOne(&platform, slots);
  ASSERT_EQ(PLAYER_TWO_X, slots[COOP_PLAYER_TWO].trans.x);
}

UTEST(coop, a_player_out_of_play_is_not_carried) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  slots[COOP_PLAYER_TWO].handle.type = 0;
  PlatformCarriesPlayerOne(&platform, slots);
  ASSERT_EQ(PLAYER_TWO_X, slots[COOP_PLAYER_TWO].trans.x);
}

UTEST(coop, a_player_standing_on_the_other_player_is_not_carried_by_him) {
  gool_object slots[GOOL_PLAYER_COUNT], platform;

  BothPlayersStandOn(slots, &platform);
  CoopNoteStoodOn(&slots[COOP_PLAYER_TWO], &slots[COOP_PLAYER_ONE]);
  PlatformCarriesPlayerOne(&slots[COOP_PLAYER_ONE], slots);
  ASSERT_EQ(PLAYER_TWO_X, slots[COOP_PLAYER_TWO].trans.x);
}

#define LEAF_SLIDE_X 0x400
#define LEAF_SLIDE_Y 0x200
#define LEAF_SLIDE_Z 0x800
#define LEAF_NOW_X   (PLATFORM_X + LEAF_SLIDE_X)
#define LEAF_NOW_Z   (PLATFORM_Z + LEAF_SLIDE_Z)
#define QUARTER_TURN 0x400
#define WHERE_ITS_SCRIPT_LEFT_HIM_X 0x123

static void SlideLeaf(gool_object *leaf) {
  leaf->trans.x += LEAF_SLIDE_X;
  leaf->trans.y += LEAF_SLIDE_Y;
  leaf->trans.z += LEAF_SLIDE_Z;
}

static void ScriptSlides(gool_object *player) {
  ScriptCarries(player, LEAF_SLIDE_X, LEAF_SLIDE_Y, LEAF_SLIDE_Z);
}

#define AS_FAR_OUT 4
#define DRAWN_IN   3
#define BOX_DRAWN_IN (BOX_WIDTH * DRAWN_IN / 4)

/* as a leaf's script turns a crash a quarter turn about it, either way, leaving him
   that many quarters as far from its middle */
static void ScriptTurns(gool_object *player, gool_object *leaf, int32_t turn, int quarters_out) {
  int32_t across_x, across_z, way;

  across_x = player->trans.x - leaf->trans.x;
  across_z = player->trans.z - leaf->trans.z;
  way = turn / QUARTER_TURN;
  player->target_rot.x += turn;
  player->trans.x = leaf->trans.x + way * across_z * quarters_out / 4;
  player->trans.z = leaf->trans.z - way * across_x * quarters_out / 4;
}

/* as a leaf's script does with two players on it: slides the one touching it,
   turns the one it aims at */
static void LeafSlidesPlayerTwoAndTurnsPlayerOne(gool_object *leaf, gool_object *slots,
  int32_t turn, int quarters_out) {
  coop_players_before before;

  leaf->collider = &slots[COOP_PLAYER_TWO];
  leaf->player = &slots[COOP_PLAYER_ONE];
  CoopNotePlayers(leaf, &before);
  SlideLeaf(leaf);
  ScriptSlides(&slots[COOP_PLAYER_TWO]);
  ScriptTurns(&slots[COOP_PLAYER_ONE], leaf, turn, quarters_out);
  CoopCarryRiders(leaf, &before);
}

/* and with the one it aims at also the one touching it */
static void LeafSlidesAndTurnsPlayerOne(gool_object *leaf, gool_object *slots, int quarters_out) {
  coop_players_before before;

  leaf->collider = &slots[COOP_PLAYER_ONE];
  leaf->player = &slots[COOP_PLAYER_ONE];
  CoopNotePlayers(leaf, &before);
  SlideLeaf(leaf);
  ScriptSlides(&slots[COOP_PLAYER_ONE]);
  ScriptTurns(&slots[COOP_PLAYER_ONE], leaf, QUARTER_TURN, quarters_out);
  CoopCarryRiders(leaf, &before);
}

/* and leaving him somewhere no turn about it would */
static void LeafSlidesAndTurnsPlayerOneItsOwnWay(gool_object *leaf, gool_object *slots) {
  coop_players_before before;

  leaf->collider = &slots[COOP_PLAYER_ONE];
  leaf->player = &slots[COOP_PLAYER_ONE];
  CoopNotePlayers(leaf, &before);
  SlideLeaf(leaf);
  slots[COOP_PLAYER_ONE].target_rot.x += QUARTER_TURN;
  slots[COOP_PLAYER_ONE].trans.x = WHERE_ITS_SCRIPT_LEFT_HIM_X;
  CoopCarryRiders(leaf, &before);
}

UTEST(coop, riders_of_a_leaf_whose_script_carried_no_one_stay_where_they_are) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;
  coop_players_before before;

  BothPlayersStandOn(slots, &leaf);
  CoopNotePlayers(&leaf, &before);
  SlideLeaf(&leaf);
  CoopCarryRiders(&leaf, &before);
  ASSERT_EQ(PLAYER_TWO_X, slots[COOP_PLAYER_TWO].trans.x);
}

/* a quarter turn carries a rider from the leaf's right (+x) round to behind it (-z) */
UTEST(coop, the_rider_a_leaf_slid_is_carried_a_quarter_turn_round_it) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, AS_FAR_OUT);
  ASSERT_EQ(LEAF_NOW_X, slots[COOP_PLAYER_TWO].trans.x);
  ASSERT_EQ(LEAF_NOW_Z - BOX_WIDTH, slots[COOP_PLAYER_TWO].trans.z);
}

/* and the other way, round to in front of it (+z) */
UTEST(coop, a_leaf_turning_the_other_way_carries_its_rider_round_the_other_way) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, -QUARTER_TURN, AS_FAR_OUT);
  ASSERT_EQ(LEAF_NOW_X, slots[COOP_PLAYER_TWO].trans.x);
  ASSERT_EQ(LEAF_NOW_Z + BOX_WIDTH, slots[COOP_PLAYER_TWO].trans.z);
}

UTEST(coop, the_rider_a_leaf_slid_faces_round_with_it) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, AS_FAR_OUT);
  ASSERT_EQ(STARTED_HEADING + QUARTER_TURN, slots[COOP_PLAYER_TWO].target_rot.x);
}

/* a quarter turn carries a rider from behind the leaf (-z) round to its left (-x) */
UTEST(coop, the_rider_a_leaf_turned_is_carried_round_from_where_it_slid_to) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, AS_FAR_OUT);
  ASSERT_EQ(LEAF_NOW_X - BOX_WIDTH, slots[COOP_PLAYER_ONE].trans.x);
  ASSERT_EQ(LEAF_NOW_Z, slots[COOP_PLAYER_ONE].trans.z);
}

UTEST(coop, the_rider_a_leaf_turned_rises_with_it) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, AS_FAR_OUT);
  ASSERT_EQ(PLATFORM_Y + LEAF_SLIDE_Y, slots[COOP_PLAYER_ONE].trans.y);
}

UTEST(coop, the_rider_a_leaf_turned_faces_a_quarter_turn_round) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, AS_FAR_OUT);
  ASSERT_EQ(STARTED_HEADING + QUARTER_TURN, slots[COOP_PLAYER_ONE].target_rot.x);
}

UTEST(coop, the_rider_a_leaf_turned_gets_the_status_it_gave_the_one_it_slid) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, AS_FAR_OUT);
  ASSERT_TRUE(slots[COOP_PLAYER_ONE].status_a & GOOL_FLAG_GROUNDLAND);
}

UTEST(coop, a_rider_a_leaf_turned_gets_the_slide_it_gave_a_player_at_its_side) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  CoopNoteStoodOn(&slots[COOP_PLAYER_TWO], 0);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, AS_FAR_OUT);
  ASSERT_EQ(LEAF_NOW_X - BOX_WIDTH, slots[COOP_PLAYER_ONE].trans.x);
}

UTEST(coop, a_rider_a_turning_leaf_left_alone_is_carried_round_it) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesAndTurnsPlayerOne(&leaf, slots, AS_FAR_OUT);
  ASSERT_EQ(LEAF_NOW_X, slots[COOP_PLAYER_TWO].trans.x);
  ASSERT_EQ(LEAF_NOW_Z - BOX_WIDTH, slots[COOP_PLAYER_TWO].trans.z);
}

UTEST(coop, a_rider_a_turning_leaf_left_alone_faces_round_with_it) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesAndTurnsPlayerOne(&leaf, slots, AS_FAR_OUT);
  ASSERT_EQ(STARTED_HEADING + QUARTER_TURN, slots[COOP_PLAYER_TWO].target_rot.x);
}

UTEST(coop, a_rider_a_turning_leaf_left_alone_rises_with_it) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesAndTurnsPlayerOne(&leaf, slots, AS_FAR_OUT);
  ASSERT_EQ(PLATFORM_Y + LEAF_SLIDE_Y, slots[COOP_PLAYER_TWO].trans.y);
}

#define KNOCKED_HEADING 0xC00

/* as a shield's script does to the player walking into it, here with player two
   standing on the shield's owner */
static void ObjectUnderPlayerTwoKnocksPlayerOne(gool_object *object, gool_object *slots) {
  coop_players_before before;

  CoopNoteStoodOn(&slots[COOP_PLAYER_ONE], 0);
  object->collider = &slots[COOP_PLAYER_ONE];
  object->player = &slots[COOP_PLAYER_TWO];
  CoopNotePlayers(object, &before);
  slots[COOP_PLAYER_ONE].target_rot.x = KNOCKED_HEADING;
  CoopCarryRiders(object, &before);
}

UTEST(coop, a_player_knocked_away_from_an_object_faces_the_way_it_turned_him) {
  gool_object slots[GOOL_PLAYER_COUNT], native;

  BothPlayersStandOn(slots, &native);
  ObjectUnderPlayerTwoKnocksPlayerOne(&native, slots);
  ASSERT_EQ(KNOCKED_HEADING, slots[COOP_PLAYER_ONE].target_rot.x);
}

UTEST(coop, a_rider_stays_put_when_his_object_knocks_the_other_player_away) {
  gool_object slots[GOOL_PLAYER_COUNT], native;

  BothPlayersStandOn(slots, &native);
  ObjectUnderPlayerTwoKnocksPlayerOne(&native, slots);
  ASSERT_EQ(PLAYER_TWO_X, slots[COOP_PLAYER_TWO].trans.x);
  ASSERT_EQ(PLATFORM_Z, slots[COOP_PLAYER_TWO].trans.z);
}

UTEST(coop, a_rider_keeps_his_facing_when_his_object_knocks_the_other_player_away) {
  gool_object slots[GOOL_PLAYER_COUNT], native;

  BothPlayersStandOn(slots, &native);
  ObjectUnderPlayerTwoKnocksPlayerOne(&native, slots);
  ASSERT_EQ(STARTED_HEADING, slots[COOP_PLAYER_TWO].target_rot.x);
}

/* jumping off: the leaf's script still carries him on the frames he is just above it */
UTEST(coop, a_player_a_leaf_carried_in_the_air_stays_as_its_script_put_him) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  CoopNoteStoodOn(&slots[COOP_PLAYER_TWO], 0);
  slots[COOP_PLAYER_ONE].status_a &= ~GOOL_FLAG_ATOP_OBJECT;
  LeafSlidesAndTurnsPlayerOneItsOwnWay(&leaf, slots);
  ASSERT_EQ(WHERE_ITS_SCRIPT_LEFT_HIM_X, slots[COOP_PLAYER_ONE].trans.x);
}

UTEST(coop, a_lone_rider_a_leaf_slid_and_turned_stays_as_its_script_put_him) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  CoopNoteStoodOn(&slots[COOP_PLAYER_TWO], 0);
  LeafSlidesAndTurnsPlayerOneItsOwnWay(&leaf, slots);
  ASSERT_EQ(WHERE_ITS_SCRIPT_LEFT_HIM_X, slots[COOP_PLAYER_ONE].trans.x);
}

UTEST(coop, a_rider_a_turning_leaf_left_alone_is_drawn_in_as_far_as_the_one_it_turned) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesAndTurnsPlayerOne(&leaf, slots, DRAWN_IN);
  ASSERT_EQ(LEAF_NOW_X, slots[COOP_PLAYER_TWO].trans.x);
  ASSERT_EQ(LEAF_NOW_Z - BOX_DRAWN_IN, slots[COOP_PLAYER_TWO].trans.z);
}

UTEST(coop, the_rider_a_leaf_slid_is_drawn_in_as_far_as_the_one_it_turned) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, DRAWN_IN);
  ASSERT_EQ(LEAF_NOW_X, slots[COOP_PLAYER_TWO].trans.x);
  ASSERT_EQ(LEAF_NOW_Z - BOX_DRAWN_IN, slots[COOP_PLAYER_TWO].trans.z);
}

UTEST(coop, the_rider_a_leaf_turned_is_drawn_in_from_where_it_slid_to) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  LeafSlidesPlayerTwoAndTurnsPlayerOne(&leaf, slots, QUARTER_TURN, DRAWN_IN);
  ASSERT_EQ(LEAF_NOW_X - BOX_DRAWN_IN, slots[COOP_PLAYER_ONE].trans.x);
  ASSERT_EQ(LEAF_NOW_Z, slots[COOP_PLAYER_ONE].trans.z);
}

/* a turned rider at the leaf's middle is too near it to tell how far he was drawn in */
UTEST(coop, a_rider_stays_as_far_out_when_the_one_the_leaf_turned_is_at_its_middle) {
  gool_object slots[GOOL_PLAYER_COUNT], leaf;

  BothPlayersStandOn(slots, &leaf);
  slots[COOP_PLAYER_ONE].trans = leaf.trans;
  LeafSlidesAndTurnsPlayerOne(&leaf, slots, DRAWN_IN);
  ASSERT_EQ(LEAF_NOW_Z - BOX_WIDTH, slots[COOP_PLAYER_TWO].trans.z);
}

#define FADING_TO_BLACK -224 /* a fade out, part way */
#define FADING_IN       288  /* a fade in, as a level starts */

UTEST(coop, a_fade_to_black_is_hidden_while_one_is_down_and_another_plays_with_respawn_on) {
  ASSERT_TRUE(CoopHidesFade(FADING_TO_BLACK, 1, 1));
}

UTEST(coop, a_black_screen_is_hidden_while_one_is_down_and_another_plays_with_respawn_on) {
  ASSERT_TRUE(CoopHidesFade(-1, 1, 1));
}

UTEST(coop, a_fade_to_black_shows_with_respawn_off) {
  ASSERT_FALSE(CoopHidesFade(FADING_TO_BLACK, 0, 1));
}

UTEST(coop, a_fade_to_black_shows_when_no_one_plays_on) {
  ASSERT_FALSE(CoopHidesFade(FADING_TO_BLACK, 1, 0));
}

UTEST(coop, a_fade_in_shows_while_one_is_down_and_another_plays) {
  ASSERT_FALSE(CoopHidesFade(FADING_IN, 1, 1));
}

UTEST(coop, no_fade_is_hidden) {
  ASSERT_FALSE(CoopHidesFade(0, 1, 1));
}
