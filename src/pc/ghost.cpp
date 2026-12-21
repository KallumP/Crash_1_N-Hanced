#include "ghost.h"
#include "pc/gfx/gldepth.h"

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

int GhostOpacity(int frames_waited) {
  return GhostPulseBrightness(GhostPulsePhase(frames_waited));
}

static uint32_t Share(uint64_t channel, int percent) {
  return (uint32_t)(channel * percent / 100);
}

/* his grey lit halfway to white, tinted blue */
static void GhostColor(rgba *color, int opacity) {
  uint64_t grey, blue;

  grey = ((uint64_t)color->r + color->g + color->b) / 3;
  blue = grey + (UINT32_MAX - grey) / 2;
  color->r = Share(blue, GHOST_RED_PERCENT);
  color->g = Share(blue, GHOST_GREEN_PERCENT);
  color->b = (uint32_t)blue;
  color->a = (uint32_t)((uint64_t)UINT32_MAX * opacity / GHOST_OPAQUE);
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
