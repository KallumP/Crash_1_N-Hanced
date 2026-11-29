/*
 * a player's shadow outlined while he's in the air. see shadow_outline.h
 */
#include <string.h>
#include "shadow_outline.h"

/* whether a shadow (an object of code's) is outlined: a player's, with the setting on, as he's off the floor */
int ShadowOutlined(int setting_on, const char *code, int of_player, int on_floor) {
  return setting_on && of_player && !on_floor && strcmp(code, SHADOW_OUTLINE_CODE) == 0;
}

/* the outline's size: the shadow's, a quarter bigger across the floor (the shadow lies flat) */
void ShadowOutlineScale(vec *scale) {
  scale->x += scale->x / 4;
  scale->z += scale->z / 4;
}

void ShadowOutlineTint(tgeo_texinfo *info) {
  info->r = SHADOW_OUTLINE_R;
  info->g = SHADOW_OUTLINE_G;
  info->b = SHADOW_OUTLINE_B;
  info->semi_trans = SHADOW_OUTLINE_BLEND;
}
