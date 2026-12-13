#include "utest.h"
#include "embed_layout.h"

template <size_t N>
static void ExpectSameLayout(int *utest_result, const size_t (&c)[N], const size_t (&cpp)[N]) {
  for (size_t i = 0; i < N; i++) {
    EXPECT_EQ(c[i], cpp[i]);
  }
}

UTEST(embed_layout, texinfo_is_laid_out_as_in_c) {
  const size_t cpp[] = TEXINFO_LAYOUT;
  ExpectSameLayout(utest_result, c_texinfo_layout, cpp);
}

UTEST(embed_layout, texinfo2_is_laid_out_as_in_c) {
  const size_t cpp[] = TEXINFO2_LAYOUT;
  ExpectSameLayout(utest_result, c_texinfo2_layout, cpp);
}

UTEST(embed_layout, gool_bound_is_laid_out_as_in_c) {
  const size_t cpp[] = GOOL_BOUND_LAYOUT;
  ExpectSameLayout(utest_result, c_gool_bound_layout, cpp);
}

UTEST(embed_layout, zone_query_is_laid_out_as_in_c) {
  const size_t cpp[] = ZONE_QUERY_LAYOUT;
  ExpectSameLayout(utest_result, c_zone_query_layout, cpp);
}

UTEST(embed_layout, gool_object_is_laid_out_as_in_c) {
  const size_t cpp[] = GOOL_OBJECT_LAYOUT;
  ExpectSameLayout(utest_result, c_gool_object_layout, cpp);
}

UTEST(embed_layout, zone_header_is_laid_out_as_in_c) {
  const size_t cpp[] = ZONE_HEADER_LAYOUT;
  ExpectSameLayout(utest_result, c_zone_header_layout, cpp);
}

UTEST(embed_layout, title_struct_is_laid_out_as_in_c) {
  const size_t cpp[] = TITLE_STRUCT_LAYOUT;
  ExpectSameLayout(utest_result, c_title_struct_layout, cpp);
}

UTEST(embed_layout, poly3i_is_laid_out_as_in_c) {
  const size_t cpp[] = POLY3I_LAYOUT;
  ExpectSameLayout(utest_result, c_poly3i_layout, cpp);
}

UTEST(embed_layout, poly4i_is_laid_out_as_in_c) {
  const size_t cpp[] = POLY4I_LAYOUT;
  ExpectSameLayout(utest_result, c_poly4i_layout, cpp);
}
