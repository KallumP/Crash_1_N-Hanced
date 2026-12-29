#include "boulder_walls.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

/* the level's corners are on a grid of 8, and a rim's aren't quite on a circle */
#define SNAP      8
#define RIM_SLACK 24

static bool IsFlat(const level_polygon &polygon) {
  const vec *corners = polygon.corners;

  return corners[0].y == corners[1].y && corners[1].y == corners[2].y;
}

static bool IsOnRim(const boulder_pillar *pillar, const vec &corner) {
  double from_middle;

  if (corner.y > pillar->middle.y + SNAP) { return false; }
  from_middle = std::hypot(corner.x - pillar->middle.x, corner.z - pillar->middle.z);
  return std::fabs(from_middle - pillar->radius) <= RIM_SLACK;
}

static bool IsPillarsSide(const boulder_pillar *pillar, const level_polygon &polygon) {
  if (IsFlat(polygon)) { return false; }
  for (const vec &corner : polygon.corners) {
    if (!IsOnRim(pillar, corner)) { return false; }
  }
  return true;
}

static level_polygon TurnedHalfWayRound(const boulder_pillar *pillar, const level_polygon &polygon) {
  level_polygon turned;

  turned = polygon;
  for (vec &corner : turned.corners) {
    corner.x = 2 * pillar->middle.x - corner.x;
    corner.z = 2 * pillar->middle.z - corner.z;
  }
  return turned;
}

level_polygons BoulderPillarBack(const boulder_pillar *pillar, const level_polygons &level) {
  level_polygons back;

  for (const level_polygon &polygon : level) {
    if (IsPillarsSide(pillar, polygon)) { back.push_back(TurnedHalfWayRound(pillar, polygon)); }
  }
  return back;
}

level_polygons BoulderPitFarWall(const boulder_pit *pit, const level_polygons &level) {
  return level_polygons();
}
