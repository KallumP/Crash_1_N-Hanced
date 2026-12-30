#include <string.h>
#include "utest.h"
#include "pc/coop.h"
#include "pc/coop_respawn.h"
#include "pc/ghost.h"

#define NOW 5000
#define ONE (&utest_fixture->slots[COOP_PLAYER_ONE])
#define TWO (&utest_fixture->slots[COOP_PLAYER_TWO])

static const vec AWAY_FROM_THE_START = { 0x32000, -0x19000, 0x64000 }; /* any spot but the origin */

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

/* the other co-op tests find no one waiting, and no players left in this test's slots */
UTEST_F_TEARDOWN(coop_respawn) {
  int idx;

  CoopRespawnsClear(&respawns);
  for (idx=0;idx<GOOL_PLAYER_COUNT;idx++)
    players[idx] = 0;
}

static void PlayerTwoWaitsFrom(uint32_t now) {
  players[COOP_PLAYER_TWO]->state_flags = COOP_DYING_STATE_FLAG;
  CoopRespawnWait(&respawns, COOP_PLAYER_TWO, now);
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
  PlayerTwoWaitsFrom(NOW);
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
  PlayerTwoWaitsFrom(NOW);
  ASSERT_TRUE(CoopRespawnWaits(&respawns, COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, a_waiting_player_isnt_in_play) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_FALSE(CoopPlayerInPlay(COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, clearing_puts_a_waiting_player_back_in_play) {
  PlayerTwoWaitsFrom(NOW);
  CoopRespawnsClear(&respawns);
  ASSERT_TRUE(CoopPlayerInPlay(COOP_PLAYER_TWO));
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
  ONE->trans = AWAY_FROM_THE_START;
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
  TWO->trans = AWAY_FROM_THE_START;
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
  PlayerTwoWaitsFrom(NOW);
  ASSERT_TRUE(CoopPlayerInLevel(COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, a_waiting_player_two_stays_loaded) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_TRUE(CoopStaysLoaded(TWO));
}

UTEST_F(coop_respawn, player_one_stays_loaded_while_player_two_waits) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_TRUE(CoopStaysLoaded(ONE));
}

UTEST_F(coop_respawn, the_lit_mask_holds_the_light_while_player_two_waits) {
  gool_object lit, kept;

  PlayerTwoWaitsFrom(NOW);
  ASSERT_TRUE(CoopLightHolder(&lit, &kept) == &lit);
}

UTEST_F(coop_respawn, a_player_whose_slot_is_emptied_doesnt_wait) {
  PlayerTwoWaitsFrom(NOW);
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
  PlayerTwoWaitsFrom(NOW);
  ASSERT_EQ(COOP_RESPAWN_WAITS, CoopRespawnStep(&respawns, COOP_PLAYER_TWO, NOW + 1, RUNNING));
}

UTEST_F(coop_respawn, a_due_player_respawns) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_EQ(COOP_RESPAWN_RESPAWNS,
    CoopRespawnStep(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES, RUNNING));
}

UTEST_F(coop_respawn, a_due_player_waits_while_the_game_is_paused) {
  PlayerTwoWaitsFrom(NOW);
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

static const vec FAR_FROM_PLAYER_ONE = { 0x80000, 0x40000, -0x80000 };

static void PlayerTwoFollowsOnce(void) {
  PlayerTwoWaitsFrom(NOW);
  players[COOP_PLAYER_ONE]->trans = AWAY_FROM_THE_START;
  players[COOP_PLAYER_TWO]->trans = FAR_FROM_PLAYER_ONE;
  CoopRespawnFollowPartner(COOP_PLAYER_TWO);
}

UTEST_F(coop_respawn, a_ghost_closes_an_eighth_of_the_gap_across) {
  PlayerTwoFollowsOnce();
  ASSERT_EQ(FAR_FROM_PLAYER_ONE.x + (AWAY_FROM_THE_START.x - FAR_FROM_PLAYER_ONE.x) / COOP_GHOST_EASE,
    TWO->trans.x);
}

UTEST_F(coop_respawn, a_ghost_closes_an_eighth_of_the_gap_to_above_his_partner) {
  int32_t above;

  PlayerTwoFollowsOnce();
  above = AWAY_FROM_THE_START.y + COOP_GHOST_LIFT;
  ASSERT_EQ(FAR_FROM_PLAYER_ONE.y + (above - FAR_FROM_PLAYER_ONE.y) / COOP_GHOST_EASE, TWO->trans.y);
}

UTEST_F(coop_respawn, a_ghost_closes_an_eighth_of_the_gap_in_depth) {
  PlayerTwoFollowsOnce();
  ASSERT_EQ(FAR_FROM_PLAYER_ONE.z + (AWAY_FROM_THE_START.z - FAR_FROM_PLAYER_ONE.z) / COOP_GHOST_EASE,
    TWO->trans.z);
}

UTEST_F(coop_respawn, a_ghost_above_his_partner_stays_there) {
  vec above;

  PlayerTwoWaitsFrom(NOW);
  ONE->trans = AWAY_FROM_THE_START;
  above = AWAY_FROM_THE_START;
  above.y += COOP_GHOST_LIFT;
  TWO->trans = above;
  CoopRespawnFollowPartner(COOP_PLAYER_TWO);
  ASSERT_EQ(above.y, TWO->trans.y);
}

UTEST_F(coop_respawn, a_ghost_faces_his_partners_way) {
  ONE->rot.y = 0x400;
  PlayerTwoFollowsOnce();
  ASSERT_EQ(ONE->rot.y, TWO->rot.y);
}

UTEST_F(coop_respawn, a_ghost_starts_as_faint_as_his_first_pulse) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_EQ(GhostOpacity(0), CoopGhostOpacity(&respawns, COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, a_ghost_is_as_opaque_as_the_last_frame_the_game_ran) {
  PlayerTwoWaitsFrom(NOW);
  CoopRespawnRuns(&respawns, COOP_PLAYER_TWO, NOW + 10);
  ASSERT_EQ(GhostOpacity(10), CoopGhostOpacity(&respawns, COOP_PLAYER_TWO));
}

UTEST_F(coop_respawn, a_ghost_takes_his_partners_size) {
  ONE->scale.x = 0x800;
  PlayerTwoFollowsOnce();
  ASSERT_EQ(ONE->scale.x, TWO->scale.x);
}

UTEST_F(coop_respawn, a_ghost_goes_into_his_partners_zone) {
  entry zone;

  ONE->zone = &zone;
  PlayerTwoFollowsOnce();
  ASSERT_EQ(ONE->zone, TWO->zone);
}

UTEST_F(coop_respawn, a_ghost_with_no_partner_stays_put) {
  PlayerTwoWaitsFrom(NOW);
  ONE->state_flags = COOP_DYING_STATE_FLAG;
  TWO->trans = FAR_FROM_PLAYER_ONE;
  CoopRespawnFollowPartner(COOP_PLAYER_TWO);
  ASSERT_EQ(FAR_FROM_PLAYER_ONE.x, TWO->trans.x);
}

UTEST_F(coop_respawn, a_player_who_has_just_died_has_waited_no_frames) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_EQ(0, CoopRespawnFramesWaited(&respawns, COOP_PLAYER_TWO, NOW));
}

UTEST_F(coop_respawn, a_player_counts_each_frame_he_waits) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_EQ(10, CoopRespawnFramesWaited(&respawns, COOP_PLAYER_TWO, NOW + 10));
}

UTEST_F(coop_respawn, a_player_still_waiting_past_his_due_frame_has_waited_the_whole_delay) {
  PlayerTwoWaitsFrom(NOW);
  ASSERT_EQ(COOP_RESPAWN_DELAY_FRAMES,
    CoopRespawnFramesWaited(&respawns, COOP_PLAYER_TWO, NOW + COOP_RESPAWN_DELAY_FRAMES + 5));
}

UTEST_F(coop_respawn, a_player_counts_his_frames_across_the_frame_count_wrapping) {
  PlayerTwoWaitsFrom(UINT32_MAX - 4);
  ASSERT_EQ(10, CoopRespawnFramesWaited(&respawns, COOP_PLAYER_TWO, 5));
}

static gool_anim standing, running;

UTEST_F(coop_respawn, a_ghost_without_an_animation_takes_his_partners) {
  ONE->anim_seq = &running;
  ONE->anim_frame = 0x300;
  PlayerTwoWaitsFrom(NOW);
  CoopRespawnFollowPartner(COOP_PLAYER_TWO);
  ASSERT_TRUE(TWO->anim_seq == &running);
  ASSERT_EQ(0x300, TWO->anim_frame);
}

UTEST_F(coop_respawn, a_ghost_with_an_animation_keeps_it) {
  ONE->anim_seq = &running;
  TWO->anim_seq = &standing;
  PlayerTwoWaitsFrom(NOW);
  CoopRespawnFollowPartner(COOP_PLAYER_TWO);
  ASSERT_TRUE(TWO->anim_seq == &standing);
}
