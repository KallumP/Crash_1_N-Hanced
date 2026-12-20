#include "utest.h"
#include "pc/ghost.h"
#include "pc/gfx/gldepth.h"
#include "pc/coop_respawn.h"

#define ADDITIVE 1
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
  ASSERT_EQ(GHOST_PULSE_CYCLE / 30, PhaseStep(0));
}

UTEST(ghost, the_pulse_quickens_as_the_respawn_nears) {
  ASSERT_GT(PhaseStep(COOP_RESPAWN_DELAY_FRAMES - 1), PhaseStep(0));
}

UTEST(ghost, a_pulse_starts_at_the_ghosts_faintest) {
  ASSERT_EQ(GHOST_FAINTEST, GhostPulseBrightness(0));
}

UTEST(ghost, a_pulse_is_brightest_halfway) {
  ASSERT_EQ(GHOST_BRIGHTEST, GhostPulseBrightness(GHOST_PULSE_CYCLE / 2));
}

UTEST(ghost, a_pulse_is_between_faint_and_bright_a_quarter_in) {
  ASSERT_EQ((GHOST_FAINTEST + GHOST_BRIGHTEST) / 2, GhostPulseBrightness(GHOST_PULSE_CYCLE / 4));
}

UTEST(ghost, the_next_pulse_starts_at_the_ghosts_faintest) {
  ASSERT_EQ(GHOST_FAINTEST, GhostPulseBrightness(GHOST_PULSE_CYCLE));
}

UTEST(ghost, a_ghost_is_as_bright_as_his_pulse) {
  ASSERT_EQ(GhostPulseBrightness(GhostPulsePhase(20)), GhostBrightness(20));
}
