#include "ghost.h"
#include "pc/gfx/gldepth.h"

/*
 * the pulses so far: their rate starts at one per first frames and grows by
 * one per first frames every first frames, so this is that rate summed up to
 * frames_waited, in phase
 */
int GhostPulsePhase(int frames_waited) {
  int first;

  first = GHOST_FIRST_PULSE_FRAMES;
  return GHOST_PULSE_CYCLE * frames_waited * (2*first + frames_waited) / (2*first*first);
}

/* how far into a pulse it is, rising from 0 at its start to half a cycle halfway, then falling */
static int RiseInto(int phase) {
  int into;

  into = phase % GHOST_PULSE_CYCLE;
  if (into < GHOST_PULSE_CYCLE / 2) { return into; }
  return GHOST_PULSE_CYCLE - into;
}

int GhostPulseOpacity(int phase) {
  int half;

  half = GHOST_PULSE_CYCLE / 2;
  return GHOST_OPACITY_MIN + (GHOST_OPACITY_MAX - GHOST_OPACITY_MIN) * RiseInto(phase) / half;
}

int GhostOpacity(int frames_waited) {
  return GhostPulseOpacity(GhostPulsePhase(frames_waited));
}

static uint32_t PercentOf(uint64_t channel, int percent) {
  return (uint32_t)(channel * percent / 100);
}

static void GhostColor(rgba *color, int opacity) {
  uint64_t grey, lit;

  grey = ((uint64_t)color->r + color->g + color->b) / 3;
  lit = grey + (UINT32_MAX - grey) / 2;
  color->r = PercentOf(lit, GHOST_RED_PERCENT);
  color->g = PercentOf(lit, GHOST_GREEN_PERCENT);
  color->b = (uint32_t)lit;
  color->a = (uint32_t)((uint64_t)UINT32_MAX * opacity / GHOST_OPACITY_SCALE);
}

#define GHOST_HIDDEN 0

void GhostTri(poly3i *tri, int opacity) {
  int i;

  if (GLPrimIsAddedOrSubtracted(tri->flags))
    opacity = GHOST_HIDDEN; /* a glow lifted to his pale colour would be a solid patch */
  tri->flags &= ~GL_PRIM_BLEND_BITS;
  tri->flags |= GL_PRIM_ALPHA_BLEND | GL_PRIM_GHOST;
  for (i=0;i<3;i++)
    GhostColor(&tri->colors[i], opacity);
}
