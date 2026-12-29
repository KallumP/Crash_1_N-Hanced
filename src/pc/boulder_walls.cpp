#include "boulder_walls.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>

/* corners meant to be in line are up to a step of a world's vertices apart */
#define SNAP 8
/* a cave pillar's corners are up to this far off a circle */
#define RIM_SLACK 80
/* a lip's floor is in two worlds, which don't quite line up */
#define LIP_SLACK_Z 30
/* a lip is uneven, and its height in the tables is about its middle's */
#define LIP_SLACK_Y 500
/* half a pillar can stand against a near wall */
#define HALF_PILLAR_RADIUS 600
/* half the path's width, and the most a pit bends from a straight line between its lips and pillars */
#define SIDE_FROM_MIDDLE_MAX (BOULDER_PATH_WIDTH / 2 + 1500)
/* a bank's side is up to 670 above the path, and a high wall's 1150 or more */
#define ABOVE_PATH_MAX 700
/* walls that carry on from each other can overlap by 37 */
#define MEET_SLACK 48
/* most of the path's tiles are 400 wide, and the cave's 504 */
#define TILE_WIDTH_MAX 512
/* more than the path drops over a tile */
#define JOIN_DROP_MAX 800

static int32_t Interpolate(int32_t from, int32_t to, double fraction) {
  return (int32_t)std::lround(from + (to - from) * fraction);
}

/* a height or a place, known at some points and in a straight line between them */
typedef std::map<int32_t, int32_t> known_points;

static int32_t ValueAt(const known_points &points, int32_t at) {
  known_points::const_iterator after, before;

  after = points.lower_bound(at);
  if (after == points.end()) { return points.rbegin()->second; }
  if (after == points.begin()) { return after->second; }
  before = std::prev(after);
  return Interpolate(
    before->second, after->second, (double)(at - before->first) / (after->first - before->first));
}

/* which way a polygon faces along the ground, longer the bigger it is; both sides of it are drawn */
typedef struct {
  int64_t x;
  int64_t z;
} ground_facing;

static ground_facing FacingOf(const level_polygon &polygon) {
  const vec &first = polygon.corners[0], &second = polygon.corners[1], &third = polygon.corners[2];
  const vec to_second = { second.x - first.x, second.y - first.y, second.z - first.z };
  const vec to_third = { third.x - first.x, third.y - first.y, third.z - first.z };
  ground_facing facing;

  facing.x = (int64_t)to_second.y * to_third.z - (int64_t)to_second.z * to_third.y;
  facing.z = (int64_t)to_second.x * to_third.y - (int64_t)to_second.y * to_third.x;
  return facing;
}

/* the walls of the shaft a cave pillar stands in face its middle */
static bool FacesAway(const boulder_pillar *pillar, const level_polygon &polygon) {
  const ground_facing facing = FacingOf(polygon);
  const vec &corner = polygon.corners[0];

  return facing.x * (corner.x - pillar->middle.x) + facing.z * (corner.z - pillar->middle.z) < 0;
}

static bool IsOnRim(const boulder_pillar *pillar, const vec &corner) {
  double from_middle;

  if (corner.y > pillar->middle.y + SNAP) { return false; }
  from_middle = std::hypot(corner.x - pillar->middle.x, corner.z - pillar->middle.z);
  return std::fabs(from_middle - pillar->radius) <= RIM_SLACK;
}

static bool IsPillarsWall(const boulder_pillar *pillar, const level_polygon &polygon) {
  if (!FacesAway(pillar, polygon)) { return false; }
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
    if (IsPillarsWall(pillar, polygon)) { back.push_back(TurnedHalfWayRound(pillar, polygon)); }
  }
  return back;
}

typedef struct {
  int32_t z;
  int32_t x;
} ground_point;

static bool operator<(const ground_point &a, const ground_point &b) {
  return a.z != b.z ? a.z < b.z : a.x < b.x;
}

typedef std::map<ground_point, int32_t> ground_tops;
typedef std::pair<ground_point, ground_point> ground_line;
typedef std::map<ground_line, upright_wall> walls_by_line;

/* the highest corner over each point on the ground that has one: an upright polygon has two */
static ground_tops TopsOf(const level_polygon &polygon) {
  ground_tops tops;
  ground_tops::iterator top;

  for (const vec &corner : polygon.corners) {
    top = tops.insert({ { corner.z, corner.x }, corner.y }).first;
    top->second = std::max(top->second, corner.y);
  }
  return tops;
}

static upright_wall WallOf(const level_polygon &polygon, const ground_tops &tops) {
  const vec *corners = polygon.corners;
  upright_wall wall;
  int end;

  end = 0;
  for (const auto &[point, y] : tops)
    wall.tops[end++] = { point.x, y, point.z };
  wall.bottom = std::min({ corners[0].y, corners[1].y, corners[2].y });
  wall.facing = FacingOf(polygon).x;
  return wall;
}

static void TakeIn(upright_wall *wall, const upright_wall &more) {
  wall->tops[0].y = std::max(wall->tops[0].y, more.tops[0].y);
  wall->tops[1].y = std::max(wall->tops[1].y, more.tops[1].y);
  wall->bottom = std::min(wall->bottom, more.bottom);
  wall->facing += more.facing;
}

boulder_level BoulderLevelOf(const level_polygons &polygons) {
  boulder_level level;
  walls_by_line walls;

  level.polygons = polygons;
  for (const level_polygon &polygon : polygons) {
    const ground_tops tops = TopsOf(polygon);
    if (tops.size() != 2) { continue; }
    const upright_wall wall = WallOf(polygon, tops);
    const ground_line line = { tops.begin()->first, tops.rbegin()->first };
    if (walls.count(line)) { TakeIn(&walls[line], wall); }
    else { walls[line] = wall; }
  }
  for (const auto &[line, wall] : walls)
    level.walls.push_back(wall);
  return level;
}

static int32_t LipsRight(const boulder_lip &lip) {
  return lip.left + BOULDER_PATH_WIDTH;
}

static int32_t LipsMiddle(const boulder_lip &lip) {
  return lip.left + BOULDER_PATH_WIDTH / 2;
}

static bool IsInLipsPlane(const boulder_lip &lip, const vec &corner) {
  return std::abs(corner.z - lip.z) <= LIP_SLACK_Z
    && corner.x >= lip.left - SNAP
    && corner.x <= LipsRight(lip) + SNAP;
}

static bool IsLipCorner(const boulder_lip &lip, const vec &corner) {
  return IsInLipsPlane(lip, corner) && std::abs(corner.y - lip.y) <= LIP_SLACK_Y;
}

/* by x, from the floor's edges along it; a wall under the lip has its third corner at the lip's z too */
static known_points LipHeights(const boulder_lip &lip, const level_polygons &level) {
  known_points heights;

  for (const level_polygon &polygon : level) {
    for (int i=0;i<3;i++) {
      const vec &a = polygon.corners[i];
      const vec &b = polygon.corners[(i+1)%3];
      const vec &third = polygon.corners[(i+2)%3];
      if (!IsLipCorner(lip, a) || !IsLipCorner(lip, b) || a.x == b.x) { continue; }
      if (std::abs(third.z - lip.z) <= LIP_SLACK_Z) { continue; }
      heights[a.x] = a.y;
      heights[b.x] = b.y;
    }
  }
  return heights;
}

static bool IsUnderLip(const boulder_lip &lip, const known_points &heights, const level_polygon &polygon) {
  for (const vec &corner : polygon.corners) {
    if (!IsInLipsPlane(lip, corner) || corner.y > ValueAt(heights, corner.x) + SNAP) { return false; }
  }
  return true;
}

/* the wall under a lip, its corners' x from the lip's left end and their y from the lip's height there */
static level_polygons WallHangingFrom(const boulder_lip &lip, const level_polygons &level) {
  const known_points heights = LipHeights(lip, level);
  level_polygons hanging;

  if (heights.empty()) { return hanging; }
  for (const level_polygon &polygon : level) {
    if (IsUnderLip(lip, heights, polygon)) { hanging.push_back(polygon); }
  }
  for (level_polygon &polygon : hanging) {
    for (vec &corner : polygon.corners) {
      corner.y -= ValueAt(heights, corner.x);
      corner.x -= lip.left;
    }
  }
  return hanging;
}

typedef struct {
  const boulder_pit *pit;
  std::vector<boulder_pillar> pillars;
  known_points middle_x; /* the middle of its path, by z: through its lips and pillars */
  known_points middle_y;
  known_points near_heights; /* its lips', by x */
  known_points far_heights;
} pit_shape;

static pit_shape ShapeOf(
    const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, const level_polygons &level) {
  pit_shape shape;

  shape.pit = pit;
  shape.pillars = pillars;
  for (const boulder_lip *lip : { &pit->near_lip, &pit->far_lip }) {
    shape.middle_x[lip->z] = LipsMiddle(*lip);
    shape.middle_y[lip->z] = lip->y;
  }
  for (const boulder_pillar &pillar : pillars) {
    shape.middle_x[pillar.middle.z] = pillar.middle.x;
    shape.middle_y[pillar.middle.z] = pillar.middle.y;
  }
  shape.near_heights = LipHeights(pit->near_lip, level);
  shape.far_heights = LipHeights(pit->far_lip, level);
  return shape;
}

static level_polygon MovedToFarLip(const pit_shape &shape, const level_polygon &hanging) {
  level_polygon moved;
  bool is_top;

  moved = hanging;
  for (vec &corner : moved.corners) {
    is_top = corner.y >= -SNAP;
    corner.x += shape.pit->far_lip.left;
    corner.y += ValueAt(shape.far_heights, corner.x);
    corner.z = shape.pit->far_lip.z + (is_top ? BOULDER_LIP_OVERHANG : 0);
  }
  return moved;
}

static bool IsPartOfPillar(const upright_wall &wall, const boulder_pillar &pillar) {
  double from_middle;

  for (const vec &top : wall.tops) {
    from_middle = std::hypot(top.x - pillar.middle.x, top.z - pillar.middle.z);
    if (from_middle > pillar.radius + RIM_SLACK) { return false; }
  }
  return true;
}

static bool IsPartOfAPillar(const pit_shape &shape, const upright_wall &wall) {
  const boulder_lip &near_lip = shape.pit->near_lip;
  const boulder_pillar half_pillar = { { LipsMiddle(near_lip), near_lip.y, near_lip.z }, HALF_PILLAR_RADIUS };

  if (IsPartOfPillar(wall, half_pillar)) { return true; }
  for (const boulder_pillar &pillar : shape.pillars) {
    if (IsPartOfPillar(wall, pillar)) { return true; }
  }
  return false;
}

static bool RunsAcrossPath(const upright_wall &wall) {
  const int32_t along = wall.tops[1].z - wall.tops[0].z;
  const int32_t across = std::abs(wall.tops[1].x - wall.tops[0].x);

  return across > 2 * along;
}

static bool IsPitsSide(const pit_shape &shape, const upright_wall &wall) {
  const int32_t middle_z = (wall.tops[0].z + wall.tops[1].z) / 2;

  if (wall.tops[0].z < shape.pit->near_lip.z - SNAP) { return false; }
  if (wall.tops[1].z > shape.pit->far_lip.z + SNAP) { return false; }
  if (wall.bottom >= ValueAt(shape.middle_y, middle_z)) { return false; }
  if (std::abs(wall.tops[0].x - ValueAt(shape.middle_x, middle_z)) > SIDE_FROM_MIDDLE_MAX) { return false; }
  return !RunsAcrossPath(wall) && !IsPartOfAPillar(shape, wall);
}

static int Outwards(const upright_wall &side) {
  return side.facing > 0 ? 1 : -1;
}

static bool Meets(const vec &a, const vec &b) {
  return std::abs(a.x - b.x) <= MEET_SLACK && std::abs(a.z - b.z) <= MEET_SLACK;
}

/* the level has some sides in two parts, whose ends don't quite line up */
static bool IsUnderAnother(const upright_wall &side, const std::vector<upright_wall> &sides) {
  for (const upright_wall &other : sides) {
    if (other.tops[0].y > side.tops[0].y
     && Meets(side.tops[0], other.tops[0]) && Meets(side.tops[1], other.tops[1])) { return true; }
  }
  return false;
}

/* the cave's walls go up to its roof: from there, a pit's depth of wall would end above the path */
static upright_wall LoweredToPath(const pit_shape &shape, const upright_wall &side) {
  upright_wall lowered;
  int32_t path_y;

  lowered = side;
  for (vec &top : lowered.tops) {
    path_y = ValueAt(shape.middle_y, top.z);
    if (top.y > path_y + ABOVE_PATH_MAX) { top.y = path_y; }
  }
  return lowered;
}

static std::vector<upright_wall> SidesOf(const pit_shape &shape, const std::vector<upright_wall> &walls) {
  std::vector<upright_wall> all, uppermost;

  for (const upright_wall &wall : walls) {
    if (IsPitsSide(shape, wall)) { all.push_back(wall); }
  }
  for (const upright_wall &side : all) {
    if (!IsUnderAnother(side, all)) { uppermost.push_back(LoweredToPath(shape, side)); }
  }
  return uppermost;
}

static bool IsNext(const vec &end, const vec &start) {
  return start.z >= end.z && start.z - end.z <= TILE_WIDTH_MAX && std::abs(start.x - end.x) <= TILE_WIDTH_MAX
      && std::abs(start.y - end.y) <= JOIN_DROP_MAX;
}

/* the nearest start to go on to from an end, or 0 if one's already there or none is near */
static const vec *NextStart(const vec &end, const std::vector<vec> &starts) {
  const vec *next;

  next = 0;
  for (const vec &start : starts) {
    if (Meets(end, start)) { return 0; }
    if (IsNext(end, start) && (!next || start.z < next->z)) { next = &start; }
  }
  return next;
}

static vec LipsEnd(const boulder_lip &lip, const known_points &heights, int outwards) {
  vec end;

  end.x = outwards < 0 ? lip.left : LipsRight(lip);
  end.y = ValueAt(heights, end.x);
  end.z = lip.z;
  return end;
}

/* where the path steps across, the level has no side if it'd face away from its own camera */
static std::vector<upright_wall> SidesAcrossSteps(
    const pit_shape &shape, const std::vector<upright_wall> &sides, int outwards) {
  std::vector<vec> ends = { LipsEnd(shape.pit->near_lip, shape.near_heights, outwards) };
  std::vector<vec> starts = { LipsEnd(shape.pit->far_lip, shape.far_heights, outwards) };
  std::vector<upright_wall> across_steps;
  const vec *next;

  for (const upright_wall &side : sides) {
    if (Outwards(side) != outwards) { continue; }
    starts.push_back(side.tops[0]);
    ends.push_back(side.tops[1]);
  }
  for (const vec &end : ends) {
    next = NextStart(end, starts);
    if (next) { across_steps.push_back({ { end, *next }, 0, outwards }); }
  }
  return across_steps;
}

typedef struct {
  level_polygons polygons;
  int32_t width;
} wall_tile;

/* what a side is made of: one tile of the copied wall, as wide as the side */
static wall_tile LeftmostTile(const level_polygons &hanging) {
  wall_tile tile;
  int32_t right_edge;

  tile.width = 0;
  for (const level_polygon &polygon : hanging) {
    right_edge = std::max({ polygon.corners[0].x, polygon.corners[1].x, polygon.corners[2].x });
    if (right_edge > TILE_WIDTH_MAX) { continue; }
    tile.polygons.push_back(polygon);
    tile.width = std::max(tile.width, right_edge);
  }
  return tile;
}

static level_polygon HungBehind(const upright_wall &side, const level_polygon &hanging, int32_t tile_width) {
  const vec &start = side.tops[0], &end = side.tops[1];
  level_polygon hung;
  double fraction;

  hung = hanging;
  for (vec &corner : hung.corners) {
    fraction = (double)corner.x / tile_width;
    corner.x = Interpolate(start.x, end.x, fraction) + Outwards(side) * BOULDER_SIDE_BEHIND;
    corner.y += Interpolate(start.y, end.y, fraction);
    corner.z = Interpolate(start.z, end.z, fraction);
  }
  return hung;
}

static level_polygons WholeSides(
    const pit_shape &shape, const std::vector<upright_wall> &walls, const wall_tile &tile) {
  const std::vector<upright_wall> sides = SidesOf(shape, walls);
  level_polygons whole;

  for (const std::vector<upright_wall> &some : {
      sides, SidesAcrossSteps(shape, sides, -1), SidesAcrossSteps(shape, sides, 1) }) {
    for (const upright_wall &side : some) {
      for (const level_polygon &polygon : tile.polygons)
        whole.push_back(HungBehind(side, polygon, tile.width));
    }
  }
  return whole;
}

boulder_pit_walls BoulderPitWalls(
    const boulder_pit *pit, const std::vector<boulder_pillar> &pillars, const boulder_level &level) {
  const pit_shape shape = ShapeOf(pit, pillars, level.polygons);
  const level_polygons hanging = WallHangingFrom(pit->copied_lip, level.polygons);
  boulder_pit_walls made;

  if (shape.near_heights.empty() || shape.far_heights.empty()) { return made; }
  for (const level_polygon &polygon : hanging)
    made.far_wall.push_back(MovedToFarLip(shape, polygon));
  made.sides = WholeSides(shape, level.walls, LeftmostTile(hanging));
  return made;
}

static void AddWorldOf(std::vector<made_world> *worlds, const level_polygons &polygons) {
  if (!polygons.empty()) { worlds->push_back(MadeWorldOf(polygons)); }
}

std::vector<made_world> BoulderMissingWalls(lid_t lid, const level_polygons &polygons) {
  const boulder_level level = BoulderLevelOf(polygons);
  std::vector<made_world> worlds;
  boulder_pit_walls made;

  for (const boulder_pit &pit : BoulderPits(lid)) {
    made = BoulderPitWalls(&pit, BoulderPillars(lid), level);
    AddWorldOf(&worlds, made.far_wall);
    AddWorldOf(&worlds, made.sides);
  }
  for (const boulder_pillar &pillar : BoulderPillars(lid))
    AddWorldOf(&worlds, BoulderPillarBack(&pillar, polygons));
  return worlds;
}
