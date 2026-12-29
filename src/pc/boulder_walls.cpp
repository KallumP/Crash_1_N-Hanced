#include "boulder_walls.h"
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>

/* the level's corners are on a grid of 8, and a rim's aren't quite on a circle */
#define SNAP      8
#define RIM_SLACK 24
/* a lip's floor is in two worlds, and uneven */
#define LIP_SLACK_ALONG 30
#define LIP_SLACK_UP    500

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

/* a lip's height, by how far across it is */
typedef std::map<int32_t, int32_t> lip_heights;

static bool IsAtLip(const boulder_lip &lip, const vec &corner) {
  return std::abs(corner.z - lip.z) <= LIP_SLACK_ALONG
    && corner.x >= lip.left - SNAP
    && corner.x <= lip.right + SNAP;
}

static bool IsOnLip(const boulder_lip &lip, const vec &corner) {
  return IsAtLip(lip, corner) && std::abs(corner.y - lip.y) <= LIP_SLACK_UP;
}

/* a floor's third corner is away from the lip, where a wall's under it isn't */
static lip_heights LipHeights(const boulder_lip &lip, const level_polygons &level) {
  lip_heights heights;

  for (const level_polygon &polygon : level) {
    for (int i=0;i<3;i++) {
      const vec &a = polygon.corners[i];
      const vec &b = polygon.corners[(i+1)%3];
      const vec &third = polygon.corners[(i+2)%3];
      if (!IsOnLip(lip, a) || !IsOnLip(lip, b) || a.x == b.x) { continue; }
      if (std::abs(third.z - lip.z) <= LIP_SLACK_ALONG) { continue; }
      heights[a.x] = a.y;
      heights[b.x] = b.y;
    }
  }
  return heights;
}

static int32_t Between(int32_t from, int32_t to, double share) {
  return (int32_t)std::lround(from + (to - from) * share);
}

static int32_t HeightAt(const lip_heights &heights, int32_t x) {
  lip_heights::const_iterator after, before;

  after = heights.lower_bound(x);
  if (after == heights.end()) { return heights.rbegin()->second; }
  if (after == heights.begin()) { return after->second; }
  before = std::prev(after);
  return Between(before->second, after->second, (double)(x - before->first) / (after->first - before->first));
}

static bool IsNearWall(const boulder_lip &lip, const lip_heights &heights, const level_polygon &polygon) {
  for (const vec &corner : polygon.corners) {
    if (!IsAtLip(lip, corner) || corner.y > HeightAt(heights, corner.x) + SNAP) { return false; }
  }
  return true;
}

static int32_t AcrossFarLip(const boulder_pit *pit, int32_t x) {
  const boulder_lip &near_lip = pit->near_lip;

  return Between(pit->far_lip.left, pit->far_lip.right,
    (double)(x - near_lip.left) / (near_lip.right - near_lip.left));
}

level_polygons BoulderPitFarWall(const boulder_pit *pit, const level_polygons &level) {
  const lip_heights near_heights = LipHeights(pit->near_lip, level);
  const lip_heights far_heights = LipHeights(pit->far_lip, level);
  level_polygons wall;
  level_polygon hung;
  int32_t under_lip;

  if (near_heights.empty() || far_heights.empty()) { return wall; }
  for (const level_polygon &polygon : level) {
    if (!IsNearWall(pit->near_lip, near_heights, polygon)) { continue; }
    hung = polygon;
    for (vec &corner : hung.corners) {
      under_lip = HeightAt(near_heights, corner.x) - corner.y;
      corner.x = AcrossFarLip(pit, corner.x);
      corner.y = HeightAt(far_heights, corner.x) - under_lip;
      corner.z = pit->far_lip.z + (under_lip <= SNAP ? BOULDER_LIP_OVERHANG : 0);
    }
    wall.push_back(hung);
  }
  return wall;
}

boulder_world BoulderWorldOf(const level_polygons &polygons) {
  boulder_world world;

  world.header.resize((sizeof(wgeo_header) + polygons.size() * sizeof(wgeo_texinfo)) / sizeof(uint32_t));
  world.polygons.resize(polygons.size());
  world.vertices.resize(polygons.size() * 3);
  return world;
}
