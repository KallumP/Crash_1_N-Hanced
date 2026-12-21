#include "utest.h"
#include "pc/ghost.h"
#include "pc/gfx/gldepth.h"
#include "pc/coop_respawn.h"

#define FULL_CHANNEL 0xFFFFFFFFu

static poly3i WhiteTri(void) {
  poly3i tri = {};
  int i;

  for (i=0;i<3;i++) {
    tri.colors[i].r = FULL_CHANNEL;
    tri.colors[i].g = FULL_CHANNEL;
    tri.colors[i].b = FULL_CHANNEL;
  }
  return tri;
}

static int PhaseStep(int frames_waited) {
  return GhostPulsePhase(frames_waited + 1) - GhostPulsePhase(frames_waited);
}

UTEST(ghost, the_pulse_starts_with_no_phase) {
  ASSERT_EQ(0, GhostPulsePhase(0));
}

UTEST(ghost, the_first_pulse_takes_about_a_second) {
  ASSERT_EQ(GHOST_PULSE_CYCLE / GHOST_FIRST_PULSE_FRAMES, PhaseStep(0));
}

UTEST(ghost, a_ghost_pulses_one_and_a_half_times_in_his_first_second) {
  ASSERT_EQ(GHOST_PULSE_CYCLE * 3 / 2, GhostPulsePhase(GHOST_FIRST_PULSE_FRAMES));
}

UTEST(ghost, a_ghost_pulses_seven_and_a_half_times_while_he_waits) {
  ASSERT_EQ(GHOST_PULSE_CYCLE * 15 / 2, GhostPulsePhase(COOP_RESPAWN_DELAY_FRAMES));
}

UTEST(ghost, the_pulse_quickens_as_the_respawn_nears) {
  ASSERT_GT(PhaseStep(COOP_RESPAWN_DELAY_FRAMES - 1), PhaseStep(0));
}

UTEST(ghost, a_pulse_starts_at_the_ghosts_faintest) {
  ASSERT_EQ(GHOST_OPACITY_MIN, GhostPulseOpacity(0));
}

UTEST(ghost, a_pulse_is_brightest_halfway) {
  ASSERT_EQ(GHOST_OPACITY_MAX, GhostPulseOpacity(GHOST_PULSE_CYCLE / 2));
}

UTEST(ghost, a_pulse_is_between_faint_and_bright_a_quarter_in) {
  ASSERT_EQ((GHOST_OPACITY_MIN + GHOST_OPACITY_MAX) / 2, GhostPulseOpacity(GHOST_PULSE_CYCLE / 4));
}

UTEST(ghost, a_pulse_is_between_bright_and_faint_three_quarters_in) {
  ASSERT_EQ((GHOST_OPACITY_MIN + GHOST_OPACITY_MAX) / 2, GhostPulseOpacity(GHOST_PULSE_CYCLE * 3 / 4));
}

UTEST(ghost, the_next_pulse_starts_at_the_ghosts_faintest) {
  ASSERT_EQ(GHOST_OPACITY_MIN, GhostPulseOpacity(GHOST_PULSE_CYCLE));
}

UTEST(ghost, a_ghost_is_as_opaque_as_his_pulse) {
  ASSERT_EQ(GhostPulseOpacity(GhostPulsePhase(20)), GhostOpacity(20));
}

UTEST(ghost, a_ghost_tri_is_marked_as_a_ghost) {
  poly3i tri = WhiteTri();

  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_TRUE(tri.flags & GL_PRIM_GHOST);
}

UTEST(ghost, a_ghost_tri_blends_by_its_alpha) {
  poly3i tri = WhiteTri();

  tri.flags = GL_PRIM_ADDITIVE;
  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ(GL_PRIM_ALPHA_BLEND, GLPrimBlendMode(tri.flags));
}

UTEST(ghost, an_additive_effect_on_a_ghost_is_hidden) {
  poly3i tri = WhiteTri();

  tri.flags = GL_PRIM_ADDITIVE;
  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ(0u, tri.colors[0].a);
}

UTEST(ghost, a_subtractive_effect_on_a_ghost_is_hidden) {
  poly3i tri = WhiteTri();

  tri.flags = GL_PRIM_SUBTRACTIVE;
  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ(0u, tri.colors[0].a);
}

UTEST(ghost, a_ghost_tri_is_depth_tested) {
  poly3i tri = WhiteTri();

  tri.flags = GL_PRIM_DEPTH;
  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_TRUE(GLPrimDepthTested(tri.flags));
}

UTEST(ghost, a_ghost_tri_keeps_its_texture_for_its_outline) {
  poly3i tri = WhiteTri();

  tri.texid = 7;
  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ(7, tri.texid);
}

UTEST(ghost, a_ghost_tri_is_as_opaque_as_its_ghost) {
  poly3i tri = WhiteTri();

  GhostTri(&tri, 128);
  ASSERT_EQ(FULL_CHANNEL / 2, tri.colors[0].a);
}

UTEST(ghost, a_white_ghost_tri_is_full_blue) {
  poly3i tri = WhiteTri();

  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ(FULL_CHANNEL, tri.colors[0].b);
}

UTEST(ghost, a_white_ghost_tri_takes_its_share_of_green) {
  poly3i tri = WhiteTri();

  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ((uint32_t)((uint64_t)FULL_CHANNEL * GHOST_GREEN_PERCENT / 100), tri.colors[1].g);
}

UTEST(ghost, a_white_ghost_tri_takes_its_share_of_red) {
  poly3i tri = WhiteTri();

  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ((uint32_t)((uint64_t)FULL_CHANNEL * GHOST_RED_PERCENT / 100), tri.colors[2].r);
}

UTEST(ghost, a_black_ghost_tri_is_lit_halfway_to_white) {
  poly3i tri = {};

  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ(FULL_CHANNEL / 2, tri.colors[0].b);
}

UTEST(ghost, a_coloured_ghost_tri_is_lit_halfway_from_its_average_to_white) {
  poly3i tri = {};

  tri.colors[0].r = 900; /* averages 300 with no green or blue */
  GhostTri(&tri, GHOST_OPACITY_MAX);
  ASSERT_EQ(300u + (FULL_CHANNEL - 300u) / 2, tri.colors[0].b);
}
