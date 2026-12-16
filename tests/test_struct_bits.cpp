#include <string.h>
#include "utest.h"
#include "geom.h"
#include "pc/gfx/pcgfx.h"
/* not used here: included so the C++ build checks their LAYOUT_ pins too */
#include "gool.h"
#include "level.h"
#include "title.h"
#include "formats/zdat.h"

static uint32_t RgninfoWord(const texinfo &info) {
  uint32_t word;
  memcpy(&word, reinterpret_cast<const char *>(&info) + 8, sizeof(word));
  return word;
}

static uint8_t ColinfoBits(const texinfo &info) {
  return reinterpret_cast<const uint8_t *>(&info)[3];
}

static uint32_t PrimWord(const poly3i &poly) {
  uint32_t word;
  memcpy(&word, &poly, sizeof(word));
  return word;
}

UTEST(struct_bits, texinfo_offs_y_is_bits_0_to_4) {
  texinfo info = {};
  info.offs_y = 0x1F;
  ASSERT_EQ(0x0000001Fu, RgninfoWord(info));
}

UTEST(struct_bits, texinfo_clut_y_is_bits_6_to_12) {
  texinfo info = {};
  info.clut_y = 0x7F;
  ASSERT_EQ(0x00001FC0u, RgninfoWord(info));
}

UTEST(struct_bits, texinfo_offs_x_is_bits_13_to_17) {
  texinfo info = {};
  info.offs_x = 0x1F;
  ASSERT_EQ(0x0003E000u, RgninfoWord(info));
}

UTEST(struct_bits, texinfo_segment_is_bits_18_to_19) {
  texinfo info = {};
  info.segment = 3;
  ASSERT_EQ(0x000C0000u, RgninfoWord(info));
}

UTEST(struct_bits, texinfo_color_mode_is_bits_20_to_21) {
  texinfo info = {};
  info.color_mode = 3;
  ASSERT_EQ(0x00300000u, RgninfoWord(info));
}

UTEST(struct_bits, texinfo_uv_idx_is_bits_22_to_31) {
  texinfo info = {};
  info.uv_idx = 0x3FF;
  ASSERT_EQ(0xFFC00000u, RgninfoWord(info));
}

UTEST(struct_bits, texinfo_clut_x_is_the_low_4_bits_of_byte_3) {
  texinfo info = {};
  info.clut_x = 0xF;
  ASSERT_EQ(0x0F, ColinfoBits(info));
}

UTEST(struct_bits, texinfo_no_cull_is_bit_4_of_byte_3) {
  texinfo info = {};
  info.no_cull = 1;
  ASSERT_EQ(0x10, ColinfoBits(info));
}

UTEST(struct_bits, texinfo_semi_trans_is_bits_5_to_6_of_byte_3) {
  texinfo info = {};
  info.semi_trans = 3;
  ASSERT_EQ(0x60, ColinfoBits(info));
}

UTEST(struct_bits, texinfo_type_is_bit_7_of_byte_3) {
  texinfo info = {};
  info.type = 1;
  ASSERT_EQ(0x80, ColinfoBits(info));
}

UTEST(struct_bits, poly3i_type_is_the_low_2_bits_of_next) {
  poly3i poly = {};
  poly.type = 3;
  ASSERT_EQ(0x00000003u, PrimWord(poly));
}
