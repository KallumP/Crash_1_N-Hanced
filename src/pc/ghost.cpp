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

#define GHOST_ALPHA_BLEND 0 /* GLPrimBlendMode */
#define GHOST_BLEND_BITS  3
#define GHOST_UNTEXTURED  -1 /* the texid of a tri drawn in its colours alone */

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

void GhostTri(poly3i *tri, int opacity) {
  int i;

  tri->flags &= ~(GHOST_BLEND_BITS | GL_PRIM_DEPTH); /* see through, so drawn in order */
  tri->flags |= GHOST_ALPHA_BLEND | GL_PRIM_GHOST;
  tri->texid = GHOST_UNTEXTURED; /* a texture would keep its own colours, as Crash's orange back */
  for (i=0;i<3;i++)
    GhostColor(&tri->colors[i], opacity);
}
