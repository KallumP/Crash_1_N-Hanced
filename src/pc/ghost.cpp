#include "ghost.h"

int GhostPulsePhase(int frames_waited) {
  int first;

  first = GHOST_FIRST_PULSE_FRAMES;
  return GHOST_PULSE_CYCLE * frames_waited * (2*first + frames_waited) / (2*first*first);
}

int GhostPulseBrightness(int phase) {
  int half, into, rise;

  half = GHOST_PULSE_CYCLE / 2;
  into = phase % GHOST_PULSE_CYCLE;
  rise = into < half ? into : GHOST_PULSE_CYCLE - into;
  return GHOST_FAINTEST + (GHOST_BRIGHTEST - GHOST_FAINTEST) * rise / half;
}

int GhostBrightness(int frames_waited) {
  return GhostPulseBrightness(GhostPulsePhase(frames_waited));
}

#define GHOST_ADDITIVE_BLEND 1 /* GLPrimBlendMode */
#define GHOST_BLEND_BITS     3

static uint32_t Share(uint64_t channel, int percent) {
  return (uint32_t)(channel * percent / 100);
}

static void GhostColor(rgba *color, int brightness) {
  uint64_t grey, blue;

  grey = ((uint64_t)color->r + color->g + color->b) / 3;
  blue = grey * brightness / 256;
  color->r = Share(blue, GHOST_RED_PERCENT);
  color->g = Share(blue, GHOST_GREEN_PERCENT);
  color->b = (uint32_t)blue;
}

void GhostTri(poly3i *tri, int brightness) {
  int i;

  tri->flags = (tri->flags & ~GHOST_BLEND_BITS) | GHOST_ADDITIVE_BLEND;
  for (i=0;i<3;i++)
    GhostColor(&tri->colors[i], brightness);
}
