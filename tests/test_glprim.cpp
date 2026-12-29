#include "utest.h"
#include "pc/gfx/glprim.h"

#define A_GEM 1
#define NOT_A_GEM 0
#define IN_MIST 1
#define NOT_IN_MIST 0

UTEST(glprim, a_models_triangle_is_depth_tested) {
  ASSERT_EQ(GL_PRIM_SOLID | GL_PRIM_DEPTH, GLModelPrimFlags(GL_PRIM_SOLID, NOT_A_GEM, NOT_IN_MIST));
}

UTEST(glprim, a_gem_out_of_mist_is_added_to_whats_behind_it) {
  ASSERT_EQ(GL_PRIM_ADDITIVE | GL_PRIM_DEPTH, GLModelPrimFlags(GL_PRIM_ADDITIVE, A_GEM, NOT_IN_MIST));
}

UTEST(glprim, another_model_in_mist_is_added_to_whats_behind_it) {
  ASSERT_EQ(GL_PRIM_ADDITIVE | GL_PRIM_DEPTH, GLModelPrimFlags(GL_PRIM_ADDITIVE, NOT_A_GEM, IN_MIST));
}

UTEST(glprim, a_gem_in_mist_is_glass) {
  ASSERT_TRUE(GLModelPrimFlags(GL_PRIM_ADDITIVE, A_GEM, IN_MIST) & GL_PRIM_GLASS);
}

UTEST(glprim, a_gem_in_mist_is_blended_over_whats_behind_it) {
  ASSERT_EQ(GL_PRIM_ALPHA_BLEND, GLPrimBlendMode(GLModelPrimFlags(GL_PRIM_ADDITIVE, A_GEM, IN_MIST)));
}

UTEST(glprim, a_gem_in_mist_is_depth_tested) {
  ASSERT_TRUE(GLModelPrimFlags(GL_PRIM_ADDITIVE, A_GEM, IN_MIST) & GL_PRIM_DEPTH);
}

UTEST(glprim, a_gems_solid_triangle_in_mist_is_solid) {
  ASSERT_EQ(GL_PRIM_SOLID | GL_PRIM_DEPTH, GLModelPrimFlags(GL_PRIM_SOLID, A_GEM, IN_MIST));
}

UTEST(glprim, a_gems_subtractive_triangle_in_mist_is_subtractive) {
  ASSERT_EQ(GL_PRIM_SUBTRACTIVE | GL_PRIM_DEPTH, GLModelPrimFlags(GL_PRIM_SUBTRACTIVE, A_GEM, IN_MIST));
}

UTEST(glprim, glass_is_see_through) {
  ASSERT_LT(GLPrimAlpha(GL_PRIM_GLASS), 0xFFFFFFFFu);
}

UTEST(glprim, glass_is_more_there_than_not) {
  ASSERT_GT(GLPrimAlpha(GL_PRIM_GLASS), 0x80000000u);
}

UTEST(glprim, what_isnt_glass_is_solid) {
  ASSERT_EQ(0xFFFFFFFFu, GLPrimAlpha(GL_PRIM_DEPTH));
}

UTEST(glprim, the_painted_sky_is_not_misted) {
  ASSERT_FALSE(GLPrimIsMisted(GL_PRIM_SOLID | GL_PRIM_BACKDROP));
}

UTEST(glprim, the_level_is_misted) {
  ASSERT_TRUE(GLPrimIsMisted(GL_PRIM_SOLID | GL_PRIM_LEVEL));
}

UTEST(glprim, no_two_marks_share_a_bit) {
  const int marks = GL_PRIM_DEPTH | GL_PRIM_LEVEL | GL_PRIM_GHOST | GL_PRIM_BACKDROP | GL_PRIM_GLASS;

  ASSERT_EQ(GL_PRIM_DEPTH + GL_PRIM_LEVEL + GL_PRIM_GHOST + GL_PRIM_BACKDROP + GL_PRIM_GLASS, marks);
}
