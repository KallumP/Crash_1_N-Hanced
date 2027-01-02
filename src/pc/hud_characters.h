#ifndef _PC_HUD_CHARACTERS_H_
#define _PC_HUD_CHARACTERS_H_

#include "common.h"

/*
 * the characters the hud's digits don't have (pc): '/', ':' and '.', shaded
 * from orange at the top to red at the bottom with a black outline, as the
 * digits are. rgba images, rows from the top
 */
#define HUD_CHARACTER_HEIGHT  64
#define HUD_CHARACTER_OUTLINE 2 /* in pixels */

#define SLASH_WIDTH         32
#define SLASH_WIDTH_PERCENT 60 /* as drawn, of a font character's */

extern void SlashImage(uint8_t *rgba);

#define DOTS_WIDTH         16
#define DOTS_WIDTH_PERCENT (SLASH_WIDTH_PERCENT * DOTS_WIDTH / SLASH_WIDTH)
#define DOT_RADIUS         5
#define UPPER_DOT_Y        (HUD_CHARACTER_HEIGHT * 2 / 5)
#define LOWER_DOT_Y        (HUD_CHARACTER_HEIGHT * 7 / 8)

extern void ColonImage(uint8_t *rgba);
extern void PointImage(uint8_t *rgba);

#endif /* _PC_HUD_CHARACTERS_H_ */
