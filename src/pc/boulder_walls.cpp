#include "boulder_walls.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>

/* the level's corners are on a grid of 8 */
#define SNAP      8
/* a small pillar's corners are up to this far off a circle */
#define RIM_SLACK 64
/* a lip's floor is in two worlds, and uneven */
#define LIP_SLACK_ALONG 30
#define LIP_SLACK_UP    500
#define HALF_PILLAR_RADIUS   600
#define SIDE_FROM_MIDDLE_MAX 2700 /* the path is 2400 across, and bends up to 1500 from its middle */
#define MEET_SLACK           48
#define JOIN_MAX             450
#define JOIN_DROP_MAX        800
#define TILE_WIDTH_MAX       512 /* most are 400, and the cave's 504 */

static bool IsFlat(const level_polygon &polygon) {
  const vec *corners = polygon.corners;

  return corners[0].y == corners[1].y && corners[1].y == corners[2].y;
}

static bool IsOnRim(const boulder_pillar *pillar, const vec &corner) {
  double from_middle;

  if (corner.y > pillar->middle.y + SNAP) { return false; }
  if (corner.z < pillar->middle.z - SNAP) { return false; } /* a shaft's wall, round the side it's missing */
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

static bool IsUnderLip(const boulder_lip &lip, const lip_heights &heights, const level_polygon &polygon) {
  for (const vec &corner : polygon.corners) {
    if (!IsAtLip(lip, corner) || corner.y > HeightAt(heights, corner.x) + SNAP) { return false; }
  }
  return true;
}

static int32_t AcrossFarLip(const boulder_pit *pit, int32_t x) {
  const boulder_lip &copied = pit->copied_lip;

  return Between(pit->far_lip.left, pit->far_lip.right,
    (double)(x - copied.left) / (copied.right - copied.left));
}

typedef struct {
  lip_heights copied_heights;
  lip_heights far_heights;
  level_polygons copied_wall;
} pit_parts;

/* no wall without both lips */
static pit_parts PitParts(const boulder_pit *pit, const level_polygons &level) {
  pit_parts parts;

  parts.copied_heights = LipHeights(pit->copied_lip, level);
  parts.far_heights = LipHeights(pit->far_lip, level);
  if (parts.copied_heights.empty() || parts.far_heights.empty()) { return parts; }
  for (const level_polygon &polygon : level) {
    if (IsUnderLip(pit->copied_lip, parts.copied_heights, polygon)) { parts.copied_wall.push_back(polygon); }
  }
  return parts;
}

level_polygons BoulderPitFarWall(const boulder_pit *pit, const level_polygons &level) {
  pit_parts parts;
  int32_t under_lip;

  parts = PitParts(pit, level);
  for (level_polygon &polygon : parts.copied_wall) {
    for (vec &corner : polygon.corners) {
      under_lip = HeightAt(parts.copied_heights, corner.x) - corner.y;
      corner.x = AcrossFarLip(pit, corner.x);
      corner.y = HeightAt(parts.far_heights, corner.x) - under_lip;
      corner.z = pit->far_lip.z + (under_lip <= SNAP ? BOULDER_LIP_OVERHANG : 0);
    }
  }
  return parts.copied_wall;
}

/* the wall standing on a line of the ground, however many polygons it's of */
typedef struct {
  vec tops[2]; /* at the line's ends, the nearer the pit's start first */
  int32_t bottom;
  int32_t outwards; /* -1 left, 1 right */
} pit_side;

typedef std::array<int32_t, 2> ground_point; /* z, x */
typedef std::map<std::array<ground_point, 2>, pit_side> pit_sides;

/* a wall is only seen from the side its corners go round clockwise on, which is a pit's inside */
static int32_t Outwards(const level_polygon &polygon) {
  const vec &first = polygon.corners[0], &second = polygon.corners[1], &third = polygon.corners[2];
  const int64_t facing = (int64_t)(second.y - first.y) * (third.z - first.z)
                       - (int64_t)(second.z - first.z) * (third.y - first.y);

  return facing > 0 ? 1 : -1;
}

static void AddSide(pit_sides *sides, const level_polygon &polygon) {
  std::map<ground_point, int32_t> tops;
  pit_sides::iterator found;
  pit_side side;
  int32_t bottom;
  int end;

  bottom = INT32_MAX;
  for (const vec &corner : polygon.corners) {
    const ground_point at = { corner.z, corner.x };
    tops[at] = tops.count(at) ? std::max(tops[at], corner.y) : corner.y;
    bottom = std::min(bottom, corner.y);
  }
  if (tops.size() != 2) { return; }
  end = 0;
  for (const auto &top : tops)
    side.tops[end++] = { top.first[1], top.second, top.first[0] };
  side.bottom = bottom;
  side.outwards = Outwards(polygon);
  found = sides->insert({ { tops.begin()->first, tops.rbegin()->first }, side }).first;
  for (end=0;end<2;end++)
    found->second.tops[end].y = std::max(found->second.tops[end].y, side.tops[end].y);
  found->second.bottom = std::min(found->second.bottom, bottom);
}

static bool IsWithin(const boulder_pillar &pillar, const pit_side &side) {
  for (const vec &top : side.tops) {
    if (std::hypot(top.x - pillar.middle.x, top.z - pillar.middle.z) > pillar.radius + RIM_SLACK) { return false; }
  }
  return true;
}

static int32_t LipMiddle(const boulder_lip &lip) {
  return (lip.left + lip.right) / 2;
}

/* the pillars in a pit, and the half of one that can stand against its near wall */
static std::vector<boulder_pillar> PitsPillars(
    const boulder_pit *pit, const std::vector<boulder_pillar> &pillars) {
  std::vector<boulder_pillar> own;

  own.push_back({ { LipMiddle(pit->near_lip), pit->near_lip.y, pit->near_lip.z }, HALF_PILLAR_RADIUS });
  for (const boulder_pillar &pillar : pillars) {
    if (pillar.middle.z > pit->near_lip.z && pillar.middle.z < pit->far_lip.z) { own.push_back(pillar); }
  }
  return own;
}

/* from its near lip to its far one, by way of its pillars */
static vec MiddleOfPathAt(const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, int32_t z) {
  std::map<int32_t, vec> middles;
  std::map<int32_t, vec>::iterator before, after;
  vec middle;
  double share;

  for (const boulder_pillar &pillar : pillars)
    middles[pillar.middle.z] = pillar.middle;
  middles[pit->far_lip.z] = { LipMiddle(pit->far_lip), pit->far_lip.y, pit->far_lip.z };
  after = middles.upper_bound(z);
  if (after == middles.end()) { return middles.rbegin()->second; }
  if (after == middles.begin()) { return after->second; }
  before = std::prev(after);
  share = (double)(z - before->first) / (after->first - before->first);
  middle.x = Between(before->second.x, after->second.x, share);
  middle.y = Between(before->second.y, after->second.y, share);
  middle.z = z;
  return middle;
}

static bool IsPitsSide(
    const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, const pit_side &side, const vec &path) {
  int32_t along, across;

  if (side.tops[0].z < pit->near_lip.z - SNAP || side.tops[1].z > pit->far_lip.z + SNAP) { return false; }
  if (side.bottom >= path.y || std::abs(side.tops[0].x - path.x) > SIDE_FROM_MIDDLE_MAX) { return false; }
  along = side.tops[1].z - side.tops[0].z;
  across = std::abs(side.tops[1].x - side.tops[0].x);
  if (across > 2 * along) { return false; }
  for (const boulder_pillar &pillar : pillars) {
    if (IsWithin(pillar, side)) { return false; }
  }
  return true;
}

typedef struct {
  level_polygons polygons;
  int32_t width;
} wall_tile;

/* the first of a wall's, from its lip down */
static wall_tile FirstTile(const boulder_pit *pit, const pit_parts &parts) {
  wall_tile tile;
  int32_t polygons_width;

  tile.width = 0;
  for (const level_polygon &polygon : parts.copied_wall) {
    polygons_width = 0;
    for (const vec &corner : polygon.corners)
      polygons_width = std::max(polygons_width, corner.x - pit->copied_lip.left);
    if (polygons_width > TILE_WIDTH_MAX) { continue; }
    tile.polygons.push_back(polygon);
    tile.width = std::max(tile.width, polygons_width);
  }
  return tile;
}

static level_polygon HungBehind(
    const pit_side &side, const boulder_pit *pit, const pit_parts &parts,
    const level_polygon &polygon, int32_t tile_width) {
  level_polygon hung;
  double share;
  int32_t under_lip;

  hung = polygon;
  for (vec &corner : hung.corners) {
    share = (double)(corner.x - pit->copied_lip.left) / tile_width;
    under_lip = HeightAt(parts.copied_heights, corner.x) - corner.y;
    corner.x = Between(side.tops[0].x, side.tops[1].x, share) + side.outwards * BOULDER_SIDE_BEHIND;
    corner.y = Between(side.tops[0].y, side.tops[1].y, share) - under_lip;
    corner.z = Between(side.tops[0].z, side.tops[1].z, share);
  }
  return hung;
}

static bool Meets(const vec &end, const vec &start) {
  return std::abs(end.x - start.x) <= MEET_SLACK && std::abs(end.z - start.z) <= MEET_SLACK;
}

/* the level has some walls in two parts, whose ends don't quite line up */
static bool IsUnderAnother(const pit_side &side, const std::vector<pit_side> &sides) {
  for (const pit_side &other : sides) {
    if (other.outwards == side.outwards && other.tops[0].y > side.tops[0].y
     && Meets(side.tops[0], other.tops[0]) && Meets(side.tops[1], other.tops[1])) { return true; }
  }
  return false;
}

static std::vector<pit_side> PitsSides(
    const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, const level_polygons &level) {
  const std::vector<boulder_pillar> own_pillars = PitsPillars(pit, pillars);
  pit_sides sides;
  std::vector<pit_side> own, uppermost;
  vec path;

  for (const level_polygon &polygon : level)
    AddSide(&sides, polygon);
  for (const auto &placed : sides) {
    const pit_side &side = placed.second;
    path = MiddleOfPathAt(pit, own_pillars, (side.tops[0].z + side.tops[1].z) / 2);
    if (IsPitsSide(pit, own_pillars, side, path)) { own.push_back(side); }
  }
  for (const pit_side &side : own) {
    if (!IsUnderAnother(side, own)) { uppermost.push_back(side); }
  }
  return uppermost;
}

/* at most a tile further on, with no more of a drop than a path has */
static bool IsNext(const vec &end, const vec &start) {
  return start.z >= end.z && start.z - end.z <= JOIN_MAX && std::abs(start.x - end.x) <= JOIN_MAX
      && std::abs(start.y - end.y) <= JOIN_DROP_MAX;
}

/* where the path steps across, the level has no wall if it'd face away from the game's own camera */
static std::vector<pit_side> Joins(const boulder_pit *pit, const std::vector<pit_side> &sides) {
  std::vector<pit_side> joins;
  std::vector<vec> starts;
  const vec *next;
  bool is_joined;

  for (const pit_side &side : sides) {
    const vec &end = side.tops[1];
    starts = { { side.outwards < 0 ? pit->far_lip.left : pit->far_lip.right, pit->far_lip.y, pit->far_lip.z } };
    for (const pit_side &other : sides) {
      if (other.outwards == side.outwards) { starts.push_back(other.tops[0]); }
    }
    next = nullptr;
    is_joined = false;
    for (const vec &start : starts) {
      is_joined |= Meets(end, start);
      if (IsNext(end, start) && (!next || start.z < next->z)) { next = &start; }
    }
    if (next && !is_joined) { joins.push_back({ { end, *next }, side.bottom, side.outwards }); }
  }
  return joins;
}

level_polygons BoulderPitSides(
    const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, const level_polygons &level) {
  const pit_parts parts = PitParts(pit, level);
  const wall_tile tile = FirstTile(pit, parts);
  std::vector<pit_side> sides = PitsSides(pit, pillars, level);
  const std::vector<pit_side> joins = Joins(pit, sides);
  level_polygons behind;

  sides.insert(sides.end(), joins.begin(), joins.end());
  for (const pit_side &side : sides) {
    for (const level_polygon &polygon : tile.polygons)
      behind.push_back(HungBehind(side, pit, parts, polygon, tile.width));
  }
  return behind;
}

static int32_t InSnaps(int32_t length) {
  return (int32_t)std::lround((double)length / SNAP);
}

static wgeo_vertex VertexAt(const wgeo_header *header, const vec &corner, const rgb8 &color) {
  wgeo_vertex vertex = { 0 };
  int32_t z;

  z = InSnaps(corner.z - header->trans_z);
  vertex.r = color.r;
  vertex.g = color.g;
  vertex.b = color.b;
  vertex.x = InSnaps(corner.x - header->trans_x);
  vertex.y = InSnaps(corner.y - header->trans_y);
  vertex.z8 = z & 0xFF;
  vertex.z2 = (z >> 8) & 3;
  vertex.z3 = z >> 10;
  return vertex;
}

/* a wall made from one near lip's has the few pages that has, far fewer than a world can */
static int TexturePageIndex(wgeo_header *header, eid_t texture_page) {
  uint32_t i;

  for (i=0;i<header->tpag_count;i++) {
    if (header->tpags[i] == texture_page) { return i; }
  }
  header->tpags[header->tpag_count] = texture_page;
  return header->tpag_count++;
}

#define TEXTURE_WORDS (sizeof(wgeo_texinfo) / sizeof(uint32_t))

/* each with corners and a texture of its own */
static void AddToWorld(boulder_world *world, const level_polygon &polygon) {
  wgeo_header *header;
  wgeo_polygon packed = { 0 };

  header = BoulderWorldHeader(world);
  packed.a_idx = header->vert_count;
  packed.b_idx = header->vert_count + 1;
  packed.c_idx = header->vert_count + 2;
  packed.tinf_idx = header->poly_count * TEXTURE_WORDS;
  packed.tpag_idx = TexturePageIndex(header, polygon.texture_page);
  for (int i=0;i<3;i++)
    world->vertices.push_back(VertexAt(header, polygon.corners[i], polygon.colors[i]));
  world->polygons.push_back(packed);
  header->texinfos[header->texinfo_count++] = polygon.texture;
  header->vert_count += 3;
  header->poly_count++;
}

boulder_world BoulderWorldOf(const level_polygons &polygons) {
  boulder_world world;
  wgeo_header *header;

  world.header.resize(sizeof(wgeo_header) / sizeof(uint32_t) + polygons.size() * TEXTURE_WORDS);
  if (polygons.empty()) { return world; }
  header = BoulderWorldHeader(&world);
  header->trans_x = polygons[0].corners[0].x;
  header->trans_y = polygons[0].corners[0].y;
  header->trans_z = polygons[0].corners[0].z;
  for (const level_polygon &polygon : polygons)
    AddToWorld(&world, polygon);
  return world;
}

/*
 * read from the levels' own polygons: a near lip has a wall under it, and a far one is an
 * edge with none. most near walls miss a tile their own camera never saw, so theirs is
 * copied from a whole one
 */
static const boulder_lip whole_boulders_wall = { -50007, 8799, 11199, 30300 };
static const boulder_lip whole_boulder_dash_wall = { -28804, 5994, 8394, 26700 };

static const std::vector<boulder_pit> boulders_pits = {
  { { -72800, 5999, 8399, 32600 }, { -72800, 5999, 8399, 32600 }, { -72000, 5999, 8399, 32600 } },
  { whole_boulders_wall, { -68806, 7199, 9599, 31690 }, { -68006, 7199, 9599, 31480 } },
  { { -58003, 8399, 10799, 31500 }, { -58003, 8399, 10799, 31500 }, { -57203, 8399, 10799, 31450 } },
  { whole_boulders_wall, { -54803, 9199, 11599, 31500 }, { -54003, 9199, 11599, 31380 } },
  { { -52403, 9199, 11599, 30700 }, { -52403, 9199, 11599, 30700 }, { -51603, 9199, 11599, 30270 } },
  { whole_boulders_wall, { -50007, 8799, 11199, 30300 }, { -48807, 8799, 11199, 29990 } },
  { whole_boulders_wall, { -47207, 7999, 10399, 29300 }, { -46007, 7999, 10399, 29150 } },
  { whole_boulders_wall, { -16807, 7594, 9994, 26790 }, { -13604, 8794, 11194, 25760 } },
  { whole_boulders_wall, { -9604, 9194, 11594, 24990 }, { -6404, 8799, 11199, 24280 } },
  { whole_boulders_wall, { -4804, 8399, 10799, 23790 }, { -1604, 7599, 9999, 23110 } },
  { whole_boulders_wall, { 24799, 7595, 9995, 19590 }, { 30396, 9198, 11598, 18160 } },
  { whole_boulders_wall, { 31996, 9198, 11598, 17790 }, { 40399, 7596, 9996, 16000 } },
};

static const std::vector<boulder_pit> boulder_dash_pits = {
  { whole_boulder_dash_wall, { -60003, 7599, 9999, 31590 }, { -47207, 7999, 10399, 29370 } },
  { whole_boulder_dash_wall, { -35207, 6398, 8798, 28000 }, { -34407, 6398, 8798, 27760 } },
  { whole_boulder_dash_wall, { -28804, 5994, 8394, 26700 }, { -27604, 6394, 8794, 26600 } },
  { whole_boulder_dash_wall, { -16807, 7594, 9994, 26790 }, { -1604, 7599, 9999, 23150 } },
  { whole_boulder_dash_wall, { 24799, 7595, 9995, 19590 }, { 37599, 7996, 10396, 15950 } },
  { whole_boulder_dash_wall, { 66396, 7595, 9995, 13590 }, { 81600, 7598, 9998, 10000 } },
  { { 91200, 6400, 8800, 8900 }, { 91200, 6400, 8800, 8900 }, { 92394, 6396, 8796, 8650 } },
  { { 94794, 5996, 8396, 8300 }, { 94794, 5996, 8396, 8300 }, { 95994, 5996, 8396, 7570 } },
  { { 97994, 6396, 8796, 7500 }, { 97994, 6396, 8796, 7500 }, { 99194, 6396, 8796, 7360 } },
  { { 112799, 9061, 11461, -2370 }, { 112799, 9061, 11461, -2370 }, { 113999, 9197, 11597, -2420 } },
  { { 117599, 9061, 11461, -3160 }, { 117599, 9061, 11461, -3160 }, { 118782, 8691, 11091, -3560 } },
  { whole_boulder_dash_wall, { 119978, 8267, 10667, -3691 }, { 123594, 7595, 9995, 3950 } },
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
