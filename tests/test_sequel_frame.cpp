#include <string.h>
#include "utest.h"
#include "pc/sequel_model.h"
#include "pc/standin_model.h"

#define FRAME_MAX 256

static uint8_t frame[FRAME_MAX];
static size_t frame_size;
static size_t bit_at; /* bits written after the header */
static size_t header_size;

static void Put16(uint8_t *at, uint16_t value) { memcpy(at, &value, 2); }
static void Put32(uint8_t *at, uint32_t value) { memcpy(at, &value, 4); }

/* a crash 2 frame's header: offsets, vertices in all, special vertices kept as they are before its own */
static void Crash2Frame(int16_t x, int16_t y, int16_t z, int vertex_count, int special) {
  memset(frame, 0, sizeof(frame));
  Put16(frame, x); Put16(frame + 2, y); Put16(frame + 4, z);
  Put32(frame + 8, vertex_count);
  Put32(frame + 12, 0);
  Put32(frame + 16, NSStringToEID((char*)"Si1FG"));
  Put32(frame + 20, 24 + 3*special);
  header_size = 24;
  bit_at = 24*special;
  frame_size = FRAME_MAX;
}

static void Crash3Frame(int vertex_count, int collisions) {
  memset(frame, 0, sizeof(frame));
  Put16(frame, 40);
  Put32(frame + 16, vertex_count);
  Put32(frame + 20, collisions);
  Put32(frame + 24, 28 + 0x28*collisions);
  header_size = 28 + 0x28*collisions;
  bit_at = 0;
  frame_size = FRAME_MAX;
}

/* bits, first bit first, into little-endian words read from their top bit down */
static void Bits(uint32_t value, int count) {
  size_t word_at;
  uint32_t word;
  int i;

  for (i=count-1;i>=0;i--, bit_at++) {
    word_at = header_size + (bit_at / 32) * 4;
    memcpy(&word, frame + word_at, 4);
    if ((value >> i) & 1) { word |= 1u << (31 - bit_at % 32); }
    memcpy(frame + word_at, &word, 4);
  }
}

/* a signed delta of bits bits: its sign, then its bits */
static void Delta(int value, int bits) {
  Bits(value < 0, 1);
  Bits((uint32_t)value & ((1u << bits) - 1), bits);
}

static uint32_t positions[4];

/* how a vertex is compressed: its starts (x halved), and each axis' bits */
static uint32_t Position(int x, int y, int z, int x_bits, int y_bits, int z_bits) {
  return ((uint32_t)x << 25) | (z << 17) | (y << 9) | (x_bits << 6) | (z_bits << 3) | y_bits;
}

static sequel_model Compressed(int count) {
  sequel_model model;

  memset(&model, 0, sizeof(model));
  model.positions = positions;
  model.position_count = count;
  model.vertex_count = count;
  return model;
}

static sequel_model Plain(int count) {
  sequel_model model;

  memset(&model, 0, sizeof(model));
  model.vertex_count = count;
  return model;
}

UTEST(sequel_frame, a_crash_2_frame_names_its_model) {
  Crash2Frame(0, 0, 0, 1, 0);
  ASSERT_EQ(NSStringToEID((char*)"Si1FG"), SequelFrameModel(frame, frame_size));
}

UTEST(sequel_frame, a_frame_too_short_for_its_header_names_no_model) {
  Crash2Frame(0, 0, 0, 1, 0);
  ASSERT_EQ(0u, SequelFrameModel(frame, 19));
}

UTEST(sequel_frame, a_frames_offsets_are_its_first_three_halfwords) {
  sequel_model model = Plain(1);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash2Frame(-100, 200, -300, 1, 0);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4);
  ASSERT_EQ(-100, offset[0]);
  ASSERT_EQ(200, offset[1]);
  ASSERT_EQ(-300, offset[2]);
}

UTEST(sequel_frame, an_uncompressed_frames_vertices_are_bytes_of_x_y_and_z_after_its_special_ones) {
  sequel_model model = Plain(2);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash2Frame(0, 0, 0, 3, 1);
  memcpy(frame + 24, "\x01\x02\x03\x10\x20\x30\x40\x50\x60", 9);
  ASSERT_EQ(2, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4));
  ASSERT_EQ(0x10, v[0].x);
  ASSERT_EQ(0x20, v[0].y);
  ASSERT_EQ(0x30, v[0].z);
  ASSERT_EQ(0x60, v[1].z);
}

UTEST(sequel_frame, a_compressed_frames_first_vertex_is_its_start_and_delta) {
  sequel_model model = Compressed(1);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(50, 60, 70, 3, 3, 3);
  Crash2Frame(0, 0, 0, 1, 0);
  Delta(2, 3); Delta(-1, 3); Delta(3, 3); /* x, then z, then y */
  ASSERT_EQ(1, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4));
  ASSERT_EQ(100 + 2, v[0].x);
  ASSERT_EQ(60 + 3, v[0].y);
  ASSERT_EQ(70 - 1, v[0].z);
}

UTEST(sequel_frame, a_compressed_vertex_adds_on_to_the_one_before) {
  sequel_model model = Compressed(2);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(10, 10, 10, 2, 2, 2);
  positions[1] = Position(1, 2, 3, 2, 2, 2);
  Crash2Frame(0, 0, 0, 2, 0);
  Delta(0, 2); Delta(0, 2); Delta(0, 2);
  Delta(1, 2); Delta(1, 2); Delta(1, 2);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4);
  ASSERT_EQ(20 + 2 + 1, v[1].x);
  ASSERT_EQ(10 + 2 + 1, v[1].y);
  ASSERT_EQ(10 + 3 + 1, v[1].z);
}

UTEST(sequel_frame, an_axis_of_seven_bits_starts_again_from_0) {
  sequel_model model = Compressed(2);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(10, 10, 10, 1, 1, 1);
  positions[1] = Position(0, 5, 0, 1, 7, 1);
  Crash2Frame(0, 0, 0, 2, 0);
  Delta(0, 1); Delta(0, 1); Delta(0, 1);
  Delta(0, 1); Delta(0, 1); Delta(4, 7);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4);
  ASSERT_EQ(5 + 4, v[1].y);
  ASSERT_EQ(20, v[1].x);
}

UTEST(sequel_frame, an_x_axis_of_seven_bits_starts_again_from_0) {
  sequel_model model = Compressed(2);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(10, 10, 10, 1, 1, 1);
  positions[1] = Position(3, 0, 0, 7, 1, 1);
  Crash2Frame(0, 0, 0, 2, 0);
  Delta(0, 1); Delta(0, 1); Delta(0, 1);
  Delta(4, 7); Delta(0, 1); Delta(0, 1);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4);
  ASSERT_EQ(6 + 4, v[1].x);
}

UTEST(sequel_frame, a_z_axis_of_seven_bits_starts_again_from_0) {
  sequel_model model = Compressed(2);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(10, 10, 10, 1, 1, 1);
  positions[1] = Position(0, 0, 3, 1, 1, 7);
  Crash2Frame(0, 0, 0, 2, 0);
  Delta(0, 1); Delta(0, 1); Delta(0, 1);
  Delta(0, 1); Delta(4, 7); Delta(0, 1);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4);
  ASSERT_EQ(3 + 4, v[1].z);
}

UTEST(sequel_frame, a_compressed_axis_wraps_round_at_a_byte) {
  sequel_model model = Compressed(1);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(0, 250, 0, 1, 3, 1);
  Crash2Frame(0, 0, 0, 1, 0);
  Delta(0, 1); Delta(0, 1); Delta(7, 3);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4);
  ASSERT_EQ(1, v[0].y);
}

UTEST(sequel_frame, a_compressed_frames_bits_start_after_its_special_vertices) {
  sequel_model model = Compressed(1);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(0, 0, 0, 3, 3, 3);
  Crash2Frame(0, 0, 0, 3, 2);
  Delta(1, 3); Delta(2, 3); Delta(3, 3);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4);
  ASSERT_EQ(1, v[0].x);
  ASSERT_EQ(3, v[0].y);
  ASSERT_EQ(2, v[0].z);
}

UTEST(sequel_frame, a_crash_3_frames_header_is_four_bytes_longer) {
  sequel_model model = Plain(1);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash3Frame(1, 0);
  memcpy(frame + 28, "\x07\x08\x09", 3);
  ASSERT_EQ(1, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_3, &model, offset, v, 4));
  ASSERT_EQ(7, v[0].x);
  ASSERT_EQ(40, offset[0]);
}

UTEST(sequel_frame, a_frames_collision_boxes_come_before_its_vertices) {
  sequel_model model = Plain(1);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash3Frame(1, 1);
  memcpy(frame + 28 + 0x28, "\x07\x08\x09", 3);
  SequelFrameVertices(frame, frame_size, STANDIN_CRASH_3, &model, offset, v, 4);
  ASSERT_EQ(9, v[0].z);
}

UTEST(sequel_frame, a_frame_short_of_its_vertices_isnt_read) {
  sequel_model model = Plain(2);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash2Frame(0, 0, 0, 2, 0);
  ASSERT_EQ(-1, SequelFrameVertices(frame, 24 + 5, STANDIN_CRASH_2, &model, offset, v, 4));
}

UTEST(sequel_frame, a_compressed_frame_short_of_its_bits_isnt_read) {
  sequel_model model = Compressed(1);
  sequel_vertex v[4];
  int16_t offset[3];

  positions[0] = Position(0, 0, 0, 7, 7, 7);
  Crash2Frame(0, 0, 0, 1, 0);
  ASSERT_EQ(-1, SequelFrameVertices(frame, 24 + 2, STANDIN_CRASH_2, &model, offset, v, 4));
}

UTEST(sequel_frame, a_frame_of_more_vertices_than_asked_for_isnt_read) {
  sequel_model model = Plain(5);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash2Frame(0, 0, 0, 5, 0);
  ASSERT_EQ(-1, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4));
}

UTEST(sequel_frame, a_frame_of_as_many_vertices_as_asked_for_is_read) {
  sequel_model model = Plain(4);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash2Frame(0, 0, 0, 4, 0);
  ASSERT_EQ(4, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_2, &model, offset, v, 4));
}

UTEST(sequel_frame, a_frame_of_a_negative_collision_box_count_isnt_read) {
  sequel_model model = Plain(1);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash3Frame(14, 0);
  Put32(frame + 20, (uint32_t)-1);
  ASSERT_EQ(-1, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_3, &model, offset, v, 4));
}

/* so many their bytes wrap past 32 bits to 24 */
UTEST(sequel_frame, a_frame_of_more_collision_boxes_than_it_holds_isnt_read) {
  sequel_model model = Plain(1);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash3Frame(1, 0);
  Put32(frame + 20, 107374183);
  Put32(frame + 24, 28 + 24);
  ASSERT_EQ(-1, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_3, &model, offset, v, 4));
}

UTEST(sequel_frame, a_frame_whose_header_runs_past_it_isnt_read) {
  sequel_model model = Plain(0);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash3Frame((FRAME_MAX + 2 - 28) / 3, 0);
  Put32(frame + 24, FRAME_MAX + 2);
  ASSERT_EQ(-1, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_3, &model, offset, v, 4));
}

UTEST(sequel_frame, a_frame_whose_header_size_is_short_of_its_collision_boxes_isnt_read) {
  sequel_model model = Plain(1);
  sequel_vertex v[4];
  int16_t offset[3];

  Crash3Frame(1, 1);
  Put32(frame + 24, 28);
  ASSERT_EQ(-1, SequelFrameVertices(frame, frame_size, STANDIN_CRASH_3, &model, offset, v, 4));
}
