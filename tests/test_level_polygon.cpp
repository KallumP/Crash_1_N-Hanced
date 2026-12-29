#include "utest.h"
#include "pc/level_polygon.h"

#define STEP 8

static level_polygon first_polygon() {
  level_polygon polygon = { 0 };

  polygon.corners[0] = { 8279, 33486, -64830 };
  polygon.corners[1] = { 8279 + STEP, 33486, -64830 };
  polygon.corners[2] = { 8279, 33486 + STEP, -64830 };
  polygon.texture_page = 11;
  return polygon;
}

/* its corners are either side of the world's own position, further than z8 and z2 hold on their own */
static level_polygon second_polygon() {
  level_polygon polygon = { 0 };

  polygon.corners[0] = { 8279 + 3*STEP, 33486 - 5*STEP, -64830 + 130*STEP };
  polygon.corners[1] = { 8279 - 100*STEP, 33486 - 250*STEP, -64830 - 400*STEP };
  polygon.corners[2] = { 8279, 33486, -64830 + 800*STEP };
  polygon.colors[0] = { 91, 92, 93 };
  polygon.colors[1] = { 94, 95, 96 };
  polygon.colors[2] = { 97, 98, 99 };
  polygon.texture.b = 88;
  polygon.texture_page = 22;
  return polygon;
}

static made_world world_of_two() {
  return MadeWorldOf({ first_polygon(), second_polygon() });
}

static level_polygon read_back(made_world *world, int polygon_idx) {
  return LevelPolygonOf(MadeWorldHeader(world), world->vertices.data(), &world->polygons[polygon_idx]);
}

static level_polygon second_read_back() {
  made_world world = world_of_two();

  return read_back(&world, 1);
}

static bool is_at(const vec &expected, const vec &corner) {
  return corner.x == expected.x && corner.y == expected.y && corner.z == expected.z;
}

UTEST(level_polygon, a_packed_polygons_first_corner_is_where_it_was) {
  ASSERT_TRUE(is_at(second_polygon().corners[0], second_read_back().corners[0]));
}

UTEST(level_polygon, a_packed_polygons_second_corner_is_where_it_was) {
  ASSERT_TRUE(is_at(second_polygon().corners[1], second_read_back().corners[1]));
}

UTEST(level_polygon, a_packed_polygons_third_corner_is_where_it_was) {
  ASSERT_TRUE(is_at(second_polygon().corners[2], second_read_back().corners[2]));
}

UTEST(level_polygon, a_packed_corner_off_the_worlds_steps_goes_to_the_nearest) {
  level_polygon off_step = first_polygon();
  made_world world;

  off_step.corners[1].x += STEP - 1;
  world = MadeWorldOf({ off_step });
  ASSERT_EQ(8279 + 2*STEP, read_back(&world, 0).corners[1].x);
}

UTEST(level_polygon, a_packed_corner_keeps_its_color) {
  const rgb8 color = second_read_back().colors[2];

  ASSERT_EQ(97, color.r);
  ASSERT_EQ(98, color.g);
  ASSERT_EQ(99, color.b);
}

UTEST(level_polygon, a_packed_polygon_keeps_its_texture) {
  ASSERT_EQ(88, second_read_back().texture.b);
}

UTEST(level_polygon, a_packed_polygon_keeps_its_texture_page) {
  ASSERT_EQ(22u, second_read_back().texture_page);
}

UTEST(level_polygon, a_page_used_before_is_found_wherever_it_is) {
  made_world world = MadeWorldOf({ first_polygon(), second_polygon(), second_polygon() });

  ASSERT_EQ(22u, read_back(&world, 2).texture_page);
}

UTEST(level_polygon, packed_polygons_share_a_texture_page) {
  made_world world = MadeWorldOf({ second_polygon(), second_polygon() });

  ASSERT_EQ(1u, MadeWorldHeader(&world)->tpag_count);
}

UTEST(level_polygon, a_packed_polygon_is_not_animated) {
  made_world world = world_of_two();

  ASSERT_EQ(0u, (uint32_t)world.polygons[1].anim_mask);
}

UTEST(level_polygon, a_made_world_counts_its_polygons) {
  made_world world = world_of_two();

  ASSERT_EQ(2u, MadeWorldHeader(&world)->poly_count);
}

UTEST(level_polygon, a_made_world_counts_its_corners) {
  made_world world = world_of_two();

  ASSERT_EQ(6u, MadeWorldHeader(&world)->vert_count);
}

UTEST(level_polygon, a_world_of_nothing_has_no_polygons) {
  made_world world = MadeWorldOf({});

  ASSERT_EQ(0u, MadeWorldHeader(&world)->poly_count);
}
