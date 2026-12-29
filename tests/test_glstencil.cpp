#include "utest.h"
#include "pc/gfx/glstencil.h"

#define A_SHADOW (GL_PRIM_SUBTRACTIVE | GL_PRIM_DEPTH)

UTEST(glstencil, a_model_marks_where_it_is) {
  ASSERT_EQ(GL_STENCIL_MARKS_MODEL, GLStencilUseOf(GL_PRIM_SOLID | GL_PRIM_DEPTH));
}

UTEST(glstencil, the_level_marks_where_it_is) {
  ASSERT_EQ(GL_STENCIL_MARKS_LEVEL, GLStencilUseOf(GL_PRIM_SOLID | GL_PRIM_LEVEL));
}

UTEST(glstencil, a_see_through_model_marks_nothing) {
  ASSERT_EQ(GL_STENCIL_UNUSED, GLStencilUseOf(GL_PRIM_ADDITIVE | GL_PRIM_DEPTH));
}

UTEST(glstencil, a_see_through_part_of_the_level_marks_nothing) {
  ASSERT_EQ(GL_STENCIL_UNUSED, GLStencilUseOf(GL_PRIM_ADDITIVE | GL_PRIM_LEVEL));
}

UTEST(glstencil, a_ghost_marks_nothing) {
  ASSERT_EQ(GL_STENCIL_UNUSED, GLStencilUseOf(GL_PRIM_ALPHA_BLEND | GL_PRIM_DEPTH | GL_PRIM_GHOST));
}

UTEST(glstencil, a_shadow_at_the_floors_depth_is_drawn_off_models) {
  ASSERT_EQ(GL_STENCIL_OFF_MODELS, GLStencilUseOf(A_SHADOW | GL_PRIM_SHADOW_ON_FLOOR));
}

UTEST(glstencil, a_shadow_at_its_own_depth_is_drawn_on_models) {
  ASSERT_EQ(GL_STENCIL_ON_MODELS, GLStencilUseOf(A_SHADOW | GL_PRIM_SHADOW_ON_MODELS));
}
