/*
 * a player's shadow outlined while he's in the air. see shadow_outline.h
 */
#include <string.h>
#include "shadow_outline.h"

/* whether a shadow (an object of code's) is outlined: a player's, with the setting on, as he's off the floor */
int ShadowOutlined(int setting_on, const char *code, int of_player, int on_floor) {
  return setting_on && of_player && !on_floor && strcmp(code, SHADOW_OUTLINE_CODE) == 0;
}

void ShadowOutlineRing(const svtx_frame *shadow, svtx_frame *ring, tgeo_polygon *polys) {
}

void ShadowOutlineHeader(tgeo_header *header, int32_t scale) {
}
