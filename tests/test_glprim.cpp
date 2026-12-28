#include "utest.h"
#include "pc/gfx/glprim.h"

#define IN_MIST 1
#define NOT_IN_MIST 0

UTEST(glprim, a_models_triangle_is_depth_tested) {
  ASSERT_TRUE(GLModelPrimFlags(GL_PRIM_ALPHA_BLEND, NOT_IN_MIST) & GL_PRIM_DEPTH);
}

UTEST(glprim, a_gem_is_added_to_whats_behind_it) {
  ASSERT_EQ(GL_PRIM_ADDITIVE, GLPrimBlendMode(GLModelPrimFlags(GL_PRIM_ADDITIVE, NOT_IN_MIST)));
}

UTEST(glprim, a_gem_in_mist_is_blended_over_whats_behind_it) {
  ASSERT_EQ(GL_PRIM_ALPHA_BLEND, GLPrimBlendMode(GLModelPrimFlags(GL_PRIM_ADDITIVE, IN_MIST)));
}

UTEST(glprim, a_gem_in_mist_is_glass) {
  ASSERT_TRUE(GLModelPrimFlags(GL_PRIM_ADDITIVE, IN_MIST) & GL_PRIM_GLASS);
}

UTEST(glprim, a_solid_model_in_mist_is_not_glass) {
  ASSERT_FALSE(GLModelPrimFlags(GL_PRIM_ALPHA_BLEND, IN_MIST) & GL_PRIM_GLASS);
}

UTEST(glprim, a_subtractive_model_in_mist_is_subtractive) {
  ASSERT_EQ(GL_PRIM_SUBTRACTIVE, GLPrimBlendMode(GLModelPrimFlags(GL_PRIM_SUBTRACTIVE, IN_MIST)));
}

UTEST(glprim, glass_is_see_through) {
  ASSERT_EQ(GL_GLASS_ALPHA, GLPrimAlpha(GL_PRIM_GLASS));
}

UTEST(glprim, what_isnt_glass_is_solid) {
  ASSERT_EQ(0xFFFFFFFFu, GLPrimAlpha(GL_PRIM_DEPTH));
}
