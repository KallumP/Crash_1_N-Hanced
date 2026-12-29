#include "boulder_pits_and_pillars.h"

/*
 * read from the levels' own polygons. most near walls miss a tile their own camera never
 * saw, so those pits copy a whole one. a lip is where along the level it is, its left
 * end and its height, and a pillar is the middle of its top (x, y, z) and its radius
 */
static const boulder_lip whole_boulders_wall = { -50007, 8799, 30300 };
static const boulder_lip whole_boulder_dash_wall = { -28804, 5994, 26700 };
static const boulder_lip whole_cave_wall = { 117599, 9061, -3160 };

static boulder_pit PitWithWholeWall(boulder_lip near_lip, boulder_lip far_lip) {
  return { near_lip, near_lip, far_lip };
}

static boulder_pit PitInBoulders(boulder_lip near_lip, boulder_lip far_lip) {
  return { whole_boulders_wall, near_lip, far_lip };
}

static boulder_pit PitInBoulderDash(boulder_lip near_lip, boulder_lip far_lip) {
  return { whole_boulder_dash_wall, near_lip, far_lip };
}

static boulder_pit PitInCave(boulder_lip near_lip, boulder_lip far_lip) {
  return { whole_cave_wall, near_lip, far_lip };
}

static const std::vector<boulder_pit> boulders_pits = {
  PitWithWholeWall({ -72800, 5999, 32600 }, { -72000, 5999, 32600 }),
  PitInBoulders({ -68806, 7199, 31690 }, { -68006, 7199, 31480 }),
  PitInBoulders({ -58003, 8399, 31500 }, { -57203, 8399, 31450 }),
  PitInBoulders({ -54803, 9199, 31500 }, { -54003, 9199, 31380 }),
  PitWithWholeWall({ -52403, 9199, 30700 }, { -51603, 9199, 30270 }),
  PitInBoulders({ -50007, 8799, 30300 }, { -48807, 8799, 29990 }),
  PitInBoulders({ -47207, 7999, 29300 }, { -46007, 7999, 29150 }),
  PitInBoulders({ -16807, 7594, 26790 }, { -13604, 8794, 25760 }),
  PitInBoulders({ -9604, 9194, 24990 }, { -6404, 8799, 24280 }),
  PitInBoulders({ -4804, 8399, 23790 }, { -1604, 7599, 23110 }),
  PitInBoulders({ 24799, 7595, 19590 }, { 30396, 9198, 18160 }),
  PitInBoulders({ 31996, 9198, 17790 }, { 40399, 7596, 16000 }),
};

static const std::vector<boulder_pit> boulder_dash_pits = {
  PitInBoulderDash({ -60003, 7599, 31590 }, { -47207, 7999, 29370 }),
  PitInBoulderDash({ -35207, 6398, 28000 }, { -34407, 6398, 27760 }),
  PitInBoulderDash({ -28804, 5994, 26700 }, { -27604, 6394, 26600 }),
  PitInBoulderDash({ -16807, 7594, 26790 }, { -1604, 7599, 23150 }),
  PitInBoulderDash({ 24799, 7595, 19590 }, { 37599, 7996, 15950 }),
  PitInBoulderDash({ 66396, 7595, 13590 }, { 81600, 7598, 10000 }),
  PitWithWholeWall({ 91200, 6400, 8900 }, { 92394, 6396, 8650 }),
  PitWithWholeWall({ 94794, 5996, 8300 }, { 95994, 5996, 7570 }),
  PitWithWholeWall({ 97994, 6396, 7500 }, { 99194, 6396, 7360 }),
  PitInCave({ 112799, 9061, -2370 }, { 113999, 9197, -2420 }),
  PitInCave({ 117599, 9061, -3160 }, { 118782, 8691, -3560 }),
  PitInBoulderDash({ 119978, 8267, -3691 }, { 123594, 7595, 3950 }),
};

static const std::vector<boulder_pillar> boulders_pillars = {
  { { 9394, 26599, -15000 }, 600 },
  { { 10394, 24399, -7800 }, 600 },
  { { 9195, 23197, -3000 }, 600 },
  { { 9395, 19393, 26595 }, 600 },
  { { 9998, 18399, 28997 }, 600 },
  { { 9798, 16999, 36196 }, 600 },
  { { 9196, 16000, 38595 }, 600 },
};

static const std::vector<boulder_pillar> boulder_dash_pillars = {
  { { 9395, 31597, -58203 }, 600 },
  { { 9995, 31597, -55803 }, 600 },
  { { 10395, 31397, -53403 }, 600 },
  { { 10395, 30397, -51003 }, 600 },
  { { 9795, 30196, -48603 }, 600 },
  { { 9394, 26599, -15000 }, 600 },
  { { 10394, 25399, -10200 }, 600 },
  { { 9195, 23197, -3000 }, 600 },
  { { 9289, -2586, 109793 }, 420 },
  { { 10105, -2280, 112199 }, 420 },
  { { 10393, -2344, 114599 }, 420 },
  { { 10361, -2920, 116999 }, 420 },
  { { 9675, -3659, 119394 }, 420 },
  { { 8999, -3955, 121794 }, 420 },
};

const std::vector<boulder_pit> &BoulderPits(lid_t lid) {
  static const std::vector<boulder_pit> none;

  if (lid == LID_BOULDERS) { return boulders_pits; }
  if (lid == LID_BOULDERDASH) { return boulder_dash_pits; }
  return none;
}

const std::vector<boulder_pillar> &BoulderPillars(lid_t lid) {
  static const std::vector<boulder_pillar> none;

  if (lid == LID_BOULDERS) { return boulders_pillars; }
  if (lid == LID_BOULDERDASH) { return boulder_dash_pillars; }
  return none;
}
