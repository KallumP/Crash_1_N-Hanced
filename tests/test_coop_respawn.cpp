#include <string.h>
#include "utest.h"
#include "pc/coop.h"
#include "pc/coop_respawn.h"

#define NOW 5000
#define ONE (&utest_fixture->slots[COOP_PLAYER_ONE])
#define TWO (&utest_fixture->slots[COOP_PLAYER_TWO])

struct coop_respawn {
  gool_object slots[GOOL_PLAYER_COUNT];
};

/* both players in play, neither dying nor waiting */
UTEST_F_SETUP(coop_respawn) {
  int idx;

  memset(utest_fixture->slots, 0, sizeof(utest_fixture->slots));
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++) {
    players[idx] = &utest_fixture->slots[idx];
    utest_fixture->slots[idx].handle.type = 1;
  }
  CoopRespawnsClear(&respawns);
}

/* the other co-op tests find no one waiting */
UTEST_F_TEARDOWN(coop_respawn) {
  CoopRespawnsClear(&respawns);
}

UTEST_F(coop_respawn, a_dying_players_restart_is_held_while_the_other_plays) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_TRUE(CoopRespawnHoldsRestart(1, TWO));
}

UTEST_F(coop_respawn, player_ones_restart_is_held_while_player_two_plays) {
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_TRUE(CoopRespawnHoldsRestart(1, ONE));
}

UTEST_F(coop_respawn, a_dying_players_restart_goes_ahead_with_respawn_off) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopRespawnHoldsRestart(0, TWO));
}

UTEST_F(coop_respawn, a_restart_goes_ahead_when_the_other_is_dying_too) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopRespawnHoldsRestart(1, TWO));
}

UTEST_F(coop_respawn, a_restart_is_held_while_the_other_rides_an_end_pad) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  ONE->state = COOP_END_PAD_STATE;
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_TRUE(CoopRespawnHoldsRestart(1, TWO));
}

UTEST_F(coop_respawn, player_ones_restart_goes_ahead_without_player_two) {
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  TWO->handle.type = 0;
  ASSERT_FALSE(CoopRespawnHoldsRestart(1, ONE));
}

UTEST_F(coop_respawn, a_restart_goes_ahead_while_the_other_waits_to_come_back) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  TWO->state_flags = 0;
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopRespawnHoldsRestart(1, ONE));
}

UTEST_F(coop_respawn, a_restart_asked_for_by_a_player_who_isnt_dying_goes_ahead) {
  ASSERT_FALSE(CoopRespawnHoldsRestart(1, TWO));
}

UTEST_F(coop_respawn, a_restart_asked_for_by_another_object_goes_ahead) {
  gool_object other;

  memset(&other, 0, sizeof(other));
  other.state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopRespawnHoldsRestart(1, &other));
}

UTEST_F(coop_respawn, a_player_told_to_wait_waits) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_TRUE(CoopRespawnWaits(&respawns, COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, a_waiting_player_isnt_in_play) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_FALSE(CoopPlayerInPlay(COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, clearing_puts_a_waiting_player_back_in_play) {
  TWO->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  CoopRespawnsClear(&respawns);
  ASSERT_TRUE(CoopPlayerInPlay(COOP_PLAYER_TWO));
}

static void PlayerTwoWaitsFrom(uint32_t now) {
  players[COOP_PLAYER_TWO]->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, now);
}

UTEST_F(coop_respawn, a_waiting_player_is_due_back_after_the_delay) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_TRUE(CoopRespawnIsDue(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES));
}

UTEST_F(coop_respawn, a_waiting_player_isnt_due_a_frame_before_the_delay_ends) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_FALSE(CoopRespawnIsDue(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES - 1));
}

UTEST_F(coop_respawn, a_waiting_player_is_due_back_long_after_the_delay) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_TRUE(CoopRespawnIsDue(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES * 100));
}

UTEST_F(coop_respawn, a_waiting_player_is_due_back_when_the_frame_count_wraps) {
  PlayerTwoWaitsFrom(UINT32_MAX - 10);
  ASSERT_TRUE(CoopRespawnIsDue(&respawns, COOP_PLAYER_TWO, UINT32_MAX - 10 + COOP_RESPAWN_DELAY_FRAMES));
}

UTEST_F(coop_respawn, a_waiting_player_isnt_due_before_the_delay_ends_across_the_wrap) {
  PlayerTwoWaitsFrom(UINT32_MAX - 10);
  ASSERT_FALSE(CoopRespawnIsDue(&respawns, COOP_PLAYER_TWO, UINT32_MAX));
}

UTEST_F(coop_respawn, a_waiting_player_isnt_due_while_the_other_is_dying) {
  PlayerTwoWaitsFrom(NOW);
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopRespawnIsDue(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES));
}

UTEST_F(coop_respawn, a_player_who_isnt_waiting_isnt_due) {
  ASSERT_FALSE(CoopRespawnIsDue(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES));
}

static void PlayerTwoBackOnPlayerOne() {
  PlayerTwoWaitsFrom(NOW);
  players[COOP_PLAYER_TWO]->state_flags = 0;
  CoopRespawnOnPartner(&respawns, COOP_PLAYER_TWO);
}

UTEST_F(coop_respawn, a_respawned_player_starts_where_the_other_stands) {
  ONE->trans.x = 0x32000;
  ONE->trans.y = -0x19000;
  ONE->trans.z = 0x64000;
  PlayerTwoBackOnPlayerOne();
  ASSERT_EQ(ONE->trans.x, TWO->trans.x);
  ASSERT_EQ(ONE->trans.y, TWO->trans.y);
  ASSERT_EQ(ONE->trans.z, TWO->trans.z);
}

UTEST_F(coop_respawn, a_respawned_player_faces_the_way_the_other_does) {
  ONE->rot.x = 0x400;
  PlayerTwoBackOnPlayerOne();
  ASSERT_EQ(ONE->rot.x, TWO->rot.x);
}

UTEST_F(coop_respawn, a_respawned_player_turns_the_way_the_other_is_turning) {
  ONE->target_rot.x = 0x400;
  PlayerTwoBackOnPlayerOne();
  ASSERT_EQ(ONE->target_rot.x, TWO->target_rot.x);
}

UTEST_F(coop_respawn, a_respawned_player_is_in_the_other_players_zone) {
  entry zone;

  ONE->zone = &zone;
  PlayerTwoBackOnPlayerOne();
  ASSERT_TRUE(TWO->zone == &zone);
}

UTEST_F(coop_respawn, a_respawned_player_is_back_in_play) {
  PlayerTwoBackOnPlayerOne();
  ASSERT_TRUE(CoopPlayerInPlay(COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, player_one_respawns_on_player_two) {
  TWO->trans.x = 0x32000;
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnWait(&respawns, COOP_PLAYER_ONE, NOW);
  ONE->state_flags = 0;
  CoopRespawnOnPartner(&respawns, COOP_PLAYER_ONE);
  ASSERT_EQ(TWO->trans.x, ONE->trans.x);
}

UTEST_F(coop_respawn, no_one_dies_while_one_waits_to_respawn_and_another_plays) {
  PlayerTwoWaitsFrom(NOW);
  TWO->state_flags = 0;
  ASSERT_FALSE(CoopOneDiesWhileAnotherPlays());
}

UTEST_F(coop_respawn, no_one_plays_on_while_one_waits_and_the_other_is_dying) {
  PlayerTwoWaitsFrom(NOW);
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  ASSERT_FALSE(CoopOneDiesWhileAnotherPlays());
}

UTEST_F(coop_respawn, a_waiting_player_is_in_the_level) {
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_TRUE(CoopPlayerInLevel(COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, a_waiting_player_two_stays_loaded) {
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_TRUE(CoopStaysLoaded(TWO));
}

UTEST_F(coop_respawn, player_one_stays_loaded_while_player_two_waits) {
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_TRUE(CoopStaysLoaded(ONE));
}

UTEST_F(coop_respawn, the_lit_mask_holds_the_light_while_player_two_waits) {
  gool_object lit, kept;

  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_TRUE(CoopLightHolder(&lit, &kept) == &lit);
}

UTEST_F(coop_respawn, a_player_whose_slot_is_emptied_doesnt_wait) {
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  TWO->handle.type = 0;
  ASSERT_FALSE(CoopRespawnWaits(&respawns, COOP_PLAYER_TWO));
}

static void Place(gool_object *obj, gool_object *parent) {
  memset(obj, 0, sizeof(*obj));
  obj->handle.subtype = GOOL_OBJECT_SUBTYPE;
  obj->parent = parent;
}

UTEST_F(coop_respawn, a_player_belongs_to_himself) {
  TWO->handle.subtype = GOOL_OBJECT_SUBTYPE;
  ASSERT_TRUE(CoopPlayerOf(TWO) == TWO);
}

UTEST_F(coop_respawn, a_players_own_object_belongs_to_him) {
  gool_object mask;

  TWO->handle.subtype = GOOL_OBJECT_SUBTYPE;
  Place(&mask, TWO);
  ASSERT_TRUE(CoopPlayerOf(&mask) == TWO);
}

UTEST_F(coop_respawn, an_object_under_a_players_own_object_belongs_to_him) {
  gool_object mask, sparkle;

  TWO->handle.subtype = GOOL_OBJECT_SUBTYPE;
  Place(&mask, TWO);
  Place(&sparkle, &mask);
  ASSERT_TRUE(CoopPlayerOf(&sparkle) == TWO);
}

UTEST_F(coop_respawn, an_object_under_no_player_belongs_to_no_one) {
  gool_object box;

  Place(&box, 0);
  ASSERT_TRUE(CoopPlayerOf(&box) == 0);
}

#define RUNNING 1
#define PAUSED  0

UTEST_F(coop_respawn, a_player_who_isnt_waiting_plays) {
  ASSERT_EQ(COOP_RESPAWN_PLAYS, CoopRespawnStep(&respawns, COOP_PLAYER_TWO, NOW, RUNNING));
}

UTEST_F(coop_respawn, a_waiting_player_waits_until_he_is_due) {
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_EQ(COOP_RESPAWN_WAITS, CoopRespawnStep(&respawns, COOP_PLAYER_TWO, NOW + 1, RUNNING));
}

UTEST_F(coop_respawn, a_due_player_respawns) {
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_EQ(COOP_RESPAWN_RESPAWNS,
    CoopRespawnStep(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES, RUNNING));
}

UTEST_F(coop_respawn, a_due_player_waits_while_the_game_is_paused) {
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, NOW);
  ASSERT_EQ(COOP_RESPAWN_WAITS,
    CoopRespawnStep(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES, PAUSED));
}

UTEST_F(coop_respawn, a_respawned_player_takes_the_others_size) {
  ONE->scale.x = 0x800;
  PlayerTwoBackOnPlayerOne();
  ASSERT_EQ(ONE->scale.x, TWO->scale.x);
}

UTEST_F(coop_respawn, a_player_with_no_one_to_respawn_on_stays_waiting) {
  PlayerTwoWaitsFrom(NOW);
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnOnPartner(&respawns, COOP_PLAYER_TWO);
  ASSERT_TRUE(CoopRespawnWaits(&respawns, COOP_PLAYER_TWO));
}
