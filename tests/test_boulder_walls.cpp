#include "utest.h"
#include "pc/boulder_walls.h"

static level_polygon triangle(vec a, vec b, vec c) {
  level_polygon polygon = { 0 };

  polygon.corners[0] = a;
  polygon.corners[1] = b;
  polygon.corners[2] = c;
  return polygon;
}

static const boulder_pillar PILLAR = { { 1000, 500, 2000 }, 600 };

/* on the front of PILLAR's side, which faces the level's own camera */
static level_polygon pillar_front() {
  return triangle({ 1600, 500, 2000 }, { 1488, 500, 2352 }, { 1600, -200, 2000 });
}

UTEST(boulder_walls, a_pillars_back_is_its_front_turned_half_way_round) {
  const level_polygons back = BoulderPillarBack(&PILLAR, { pillar_front() });

  ASSERT_EQ(1u, back.size());
  ASSERT_EQ(512, back[0].corners[1].x);
  ASSERT_EQ(500, back[0].corners[1].y);
  ASSERT_EQ(1648, back[0].corners[1].z);
}

UTEST(boulder_walls, a_pillars_back_looks_like_its_front) {
  level_polygon front = pillar_front();
  level_polygons back;

  front.colors[2].g = 77;
  front.texture.r = 12;
  front.texture_page = 34;
  back = BoulderPillarBack(&PILLAR, { front });
  ASSERT_EQ(1u, back.size());
  ASSERT_EQ(77, back[0].colors[2].g);
  ASSERT_EQ(12, back[0].texture.r);
  ASSERT_EQ(34u, back[0].texture_page);
}

UTEST(boulder_walls, a_pillars_top_has_no_back) {
  const level_polygon top = triangle({ 1600, 500, 2000 }, { 1488, 500, 2352 }, { 1184, 500, 2576 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { top, pillar_front() }).size());
}

UTEST(boulder_walls, a_wall_away_from_the_pillars_rim_is_not_the_pillars) {
  const level_polygon beside = triangle({ 1900, 500, 2000 }, { 1900, 500, 2400 }, { 1900, -200, 2000 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { beside, pillar_front() }).size());
}

UTEST(boulder_walls, a_wall_above_the_pillar_is_not_the_pillars) {
  const level_polygon above = triangle({ 1600, 900, 2000 }, { 1488, 900, 2352 }, { 1600, 500, 2000 });

  ASSERT_EQ(1u, BoulderPillarBack(&PILLAR, { above, pillar_front() }).size());
}

/* one of boulder dash's cave's: a side's corners are 420 and 365 from its middle */
static const boulder_pillar UNEVEN_PILLAR = { { 9289, -2586, 109793 }, 420 };

static level_polygon uneven_pillar_front() {
  return triangle({ 8869, -2586, 109793 }, { 9021, -2586, 110041 }, { 8869, -2986, 109793 });
}

UTEST(boulder_walls, an_uneven_pillar_has_a_back) {
  ASSERT_EQ(1u, BoulderPillarBack(&UNEVEN_PILLAR, { uneven_pillar_front() }).size());
}

UTEST(boulder_walls, the_shaft_round_a_pillars_missing_side_is_not_the_pillars) {
  const level_polygon shaft = triangle({ 9597, -2714, 109513 }, { 9693, -2714, 109593 }, { 9597, -3058, 109513 });

  ASSERT_EQ(1u, BoulderPillarBack(&UNEVEN_PILLAR, { shaft, uneven_pillar_front() }).size());
}

/* its far lip is 100 to the right of its near one, and lower: from 400 down to 300 */
static const boulder_pit PIT = { { 1000, 0, 800, 600 }, { 1000, 0, 800, 600 }, { 3000, 100, 900, 350 } };

static level_polygon near_floor() {
  return triangle({ 0, 600, 1000 }, { 800, 600, 1000 }, { 0, 600, 600 });
}

static level_polygon far_floor() {
  return triangle({ 100, 400, 3000 }, { 900, 300, 3000 }, { 100, 400, 3400 });
}

static level_polygon near_wall() {
  return triangle({ 0, 600, 1000 }, { 400, 600, 1000 }, { 400, 100, 1000 });
}

static level_polygons far_wall_with(level_polygon polygon) {
  return BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall(), polygon });
}

UTEST(boulder_walls, a_pits_far_wall_hangs_from_its_far_lip) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(100, wall[0].corners[0].x);
  ASSERT_EQ(400, wall[0].corners[0].y);
}

UTEST(boulder_walls, a_pits_far_wall_follows_its_far_lips_slope) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(500, wall[0].corners[1].x);
  ASSERT_EQ(350, wall[0].corners[1].y);
}

UTEST(boulder_walls, a_pits_far_wall_is_as_deep_as_its_near_one) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(500, wall[0].corners[1].y - wall[0].corners[2].y);
  ASSERT_EQ(3000, wall[0].corners[2].z);
}

UTEST(boulder_walls, a_pits_far_walls_top_is_under_the_lips_ragged_edge) {
  const level_polygons wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), near_wall() });

  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(3000 + BOULDER_LIP_OVERHANG, wall[0].corners[0].z);
}

UTEST(boulder_walls, a_pits_far_wall_looks_like_its_near_one) {
  level_polygon painted = near_wall();
  level_polygons wall;

  painted.colors[0].b = 55;
  painted.texture_page = 66;
  wall = BoulderPitFarWall(&PIT, { near_floor(), far_floor(), painted });
  ASSERT_EQ(1u, wall.size());
  ASSERT_EQ(55, wall[0].colors[0].b);
  ASSERT_EQ(66u, wall[0].texture_page);
}

UTEST(boulder_walls, a_wall_beside_the_path_is_not_the_pits) {
  ASSERT_EQ(1u, far_wall_with(triangle({ 800, 600, 1000 }, { 1200, 600, 1000 }, { 800, 100, 1000 })).size());
}

UTEST(boulder_walls, a_wall_above_the_near_lip_is_not_the_pits) {
  ASSERT_EQ(1u, far_wall_with(triangle({ 0, 1200, 1000 }, { 400, 1200, 1000 }, { 0, 600, 1000 })).size());
}

UTEST(boulder_walls, a_pits_side_wall_is_not_its_near_one) {
  ASSERT_EQ(1u, far_wall_with(triangle({ 0, 600, 1000 }, { 0, 600, 1400 }, { 0, 100, 1000 })).size());
}

UTEST(boulder_walls, a_pit_without_its_far_lip_gets_no_wall) {
  ASSERT_EQ(0u, BoulderPitFarWall(&PIT, { near_floor(), near_wall() }).size());
}

/* 2000 across, both lips level */
static const boulder_pit WIDE_PIT = { { 1000, 0, 2000, 600 }, { 1000, 0, 2000, 600 }, { 3000, 0, 2000, 300 } };

static level_polygons wide_pit_with(level_polygon wall) {
  const level_polygon near_edge = triangle({ 0, 600, 1000 }, { 2000, 600, 1000 }, { 0, 600, 600 });
  const level_polygon far_edge = triangle({ 0, 300, 3000 }, { 2000, 300, 3000 }, { 0, 300, 3400 });

  return { near_edge, far_edge, wall };
}

UTEST(boulder_walls, a_pits_left_corner_goes_back_from_its_far_wall) {
  const level_polygon left = triangle({ 0, 600, 1000 }, { 400, 600, 1000 }, { 400, 100, 1000 });
  const level_polygons corners = BoulderPitCorners(&WIDE_PIT, wide_pit_with(left));

  ASSERT_EQ(1u, corners.size());
  ASSERT_EQ(-BOULDER_CORNER_BEHIND, corners[0].corners[1].x);
  ASSERT_EQ(3000 + BOULDER_LIP_OVERHANG - 400, corners[0].corners[1].z);
}

UTEST(boulder_walls, a_pits_right_corner_goes_back_from_its_far_wall) {
  const level_polygon right = triangle({ 2000, 600, 1000 }, { 1600, 600, 1000 }, { 1600, 100, 1000 });
  const level_polygons corners = BoulderPitCorners(&WIDE_PIT, wide_pit_with(right));

  ASSERT_EQ(1u, corners.size());
  ASSERT_EQ(2000 + BOULDER_CORNER_BEHIND, corners[0].corners[1].x);
  ASSERT_EQ(3000 + BOULDER_LIP_OVERHANG - 400, corners[0].corners[1].z);
}

UTEST(boulder_walls, a_pits_corner_is_as_deep_as_its_near_wall) {
  const level_polygon left = triangle({ 0, 600, 1000 }, { 400, 600, 1000 }, { 400, 100, 1000 });
  const level_polygons corners = BoulderPitCorners(&WIDE_PIT, wide_pit_with(left));

  ASSERT_EQ(1u, corners.size());
  ASSERT_EQ(300, corners[0].corners[0].y);
  ASSERT_EQ(-200, corners[0].corners[2].y);
}

UTEST(boulder_walls, the_middle_of_a_pits_near_wall_is_in_neither_corner) {
  const level_polygon left = triangle({ 0, 600, 1000 }, { 400, 600, 1000 }, { 400, 100, 1000 });
  const level_polygon middle = triangle({ 800, 600, 1000 }, { 1200, 600, 1000 }, { 800, 100, 1000 });
  level_polygons level = wide_pit_with(left);

  level.push_back(middle);
  ASSERT_EQ(1u, BoulderPitCorners(&WIDE_PIT, level).size());
}

/* where the game draws a world's vertex (SwWorldVertexPosition) */
static vec drawn_at(boulder_world *world, int vertex_idx) {
  const wgeo_header *header = BoulderWorldHeader(world);
  const wgeo_vertex *vertex = &world->vertices[vertex_idx];
  vec at;

  at.x = header->trans_x + vertex->x * 8;
  at.y = header->trans_y + vertex->y * 8;
  at.z = header->trans_z + (vertex->z8 + (vertex->z2 << 8) + (vertex->z3 << 10)) * 8;
  return at;
}

static const wgeo_texinfo *drawn_texture(boulder_world *world, int polygon_idx) {
  const uint32_t *words = reinterpret_cast<uint32_t*>(BoulderWorldHeader(world)->texinfos);

  return reinterpret_cast<const wgeo_texinfo*>(&words[world->polygons[polygon_idx].tinf_idx]);
}

static level_polygon second_polygon() {
  level_polygon polygon = triangle({ 8279, 33486, -64830 }, { 7479, 31486, -68030 }, { 8279, 33486, -58430 });

  polygon.colors[1].g = 99;
  polygon.texture.b = 88;
  polygon.texture_page = 22;
  return polygon;
}

static boulder_world world_of_two() {
  level_polygon first = triangle({ 8279, 33486, -64830 }, { 8287, 33486, -64830 }, { 8279, 33494, -64830 });

  first.texture_page = 11;
  return BoulderWorldOf({ first, second_polygon() });
}

UTEST(boulder_walls, a_made_worlds_corners_are_drawn_where_they_were) {
  boulder_world world = world_of_two();
  const vec behind = drawn_at(&world, world.polygons[1].b_idx);
  const vec ahead = drawn_at(&world, world.polygons[1].c_idx);

  ASSERT_EQ(7479, behind.x);
  ASSERT_EQ(31486, behind.y);
  ASSERT_EQ(-68030, behind.z);
  ASSERT_EQ(-58430, ahead.z);
}

UTEST(boulder_walls, a_made_worlds_corners_keep_their_colors) {
  boulder_world world = world_of_two();

  ASSERT_EQ(99, world.vertices[world.polygons[1].b_idx].g);
}

UTEST(boulder_walls, a_made_worlds_polygons_keep_their_textures) {
  boulder_world world = world_of_two();

  ASSERT_EQ(88, drawn_texture(&world, 1)->b);
  ASSERT_EQ(22u, BoulderWorldHeader(&world)->tpags[world.polygons[1].tpag_idx]);
}

UTEST(boulder_walls, a_made_worlds_polygons_share_a_texture_page) {
  boulder_world world = BoulderWorldOf({ second_polygon(), second_polygon() });

  ASSERT_EQ(1u, BoulderWorldHeader(&world)->tpag_count);
}

UTEST(boulder_walls, a_made_world_counts_its_polygons) {
  boulder_world world = world_of_two();

  ASSERT_EQ(2u, BoulderWorldHeader(&world)->poly_count);
}
