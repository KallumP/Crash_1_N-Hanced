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

void GhostTri(poly3i *tri, int brightness) {
  int i;

  tri->flags = 0;
  for (i=0;i<3;i++)
    tri->colors[i].r = tri->colors[i].g = tri->colors[i].b = 1;
}
