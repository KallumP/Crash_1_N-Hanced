#include "trial_timer_game.h"
#include "gfx.h"
#include "globals.h"
#include "gool.h"
#include "pc/boxhud.h"
#include "pc/gfx/gl.h"
#include "pc/gfx/soft.h"

#define TIMER_X (-236 << 8) /* its left edge, and its line: the screen's bottom left */
#define TIMER_Y (-84 << 8)
#define TIMER_SIZE_PERCENT 55 /* of the hud's digits: clear of PAUSED in 4:3 */
#define TIMER_NEARNESS 0x7FF /* in front of everything, a first person view's ground too */
#define CHAR_SIZE       400   /* a font character's, before scaling (GoolTextStringTransform) */
#define DOTS_WIDTH_PART (CHAR_SIZE * 30 / 100) /* as the slash is 60, and twice as wide a picture */
#define TEXT_DEPTH_MOST 0x3C00 /* as the game's text */

extern sw_transform_struct params;
extern mat16 ms_rot;
extern uint32_t screen_proj;

/* the lives counter's: they're there, off the screen, even with the hud away */
static gool_object *HudDigits() {
  gool_object *digits;

  if (!life_hud || ISERRORCODE(life_hud) || life_hud->handle.type != GOOL_OBJECT_HANDLE_TYPE) { return 0; }
  digits = life_hud->children;
  if (!digits || !digits->anim_seq || digits->anim_seq->type != GOOL_ANIM_TYPE_TEXT) { return 0; }
  return digits;
}

static int PlaceText(const gool_object *digits) {
  gool_vectors place;

  place = digits->vectors;
  place.trans = { TIMER_X, TIMER_Y, 0 };
  place.scale.x = place.scale.y = place.scale.z = HUD_DIGITS_SCALE * TIMER_SIZE_PERCENT / 100;
  return SwCalcSpriteRotMatrix(&place, &place, GOOL_FLAG_2D, 0, &ms_rot, screen_proj, TEXT_DEPTH_MOST, &params);
}

static void DrawChar(gool_object *digits, gool_font *font, char c, int32_t x, int32_t cell_width) {
  gool_glyph *glyph;
  bound2 place;

  glyph = &font->glyphs[(c >= '0' && c <= '9' ? c : '1') - ' '];
  place.p1.x = x;
  place.p2.x = x + CHAR_SIZE;
  place.p2.y = glyph->height;
  place.p1.y = place.p2.y - CHAR_SIZE;
  if (c >= '0' && c <= '9') {
    GfxTransformFontChar(digits, glyph, TIMER_NEARNESS, font->tpage, &place, GLGetPrimsTail(), 1);
    return;
  }
  place.p1.x = x + (cell_width - DOTS_WIDTH_PART) / 2;
  place.p2.x = place.p1.x + DOTS_WIDTH_PART;
  GfxTransformFontMadeChar(digits, c, glyph, TIMER_NEARNESS, &place, GLGetPrimsTail(), 1);
}

void TrialTimerDraw(const trial_timer *timer) {
  char text[TRIAL_TIMER_TEXT_MAX];
  gool_object *digits;
  gool_font *font;
  int32_t x, width, digit_width;
  int i;

  digits = HudDigits();
  if (!digits || !PlaceText(digits)) { return; }
  font = GoolTextFont(digits, &digits->anim_seq->t);
  digit_width = font->glyphs['0' - ' '].width;
  TrialTimerText(text, sizeof(text), timer->ticks);
  x = 0;
  for (i=0;text[i];i++) {
    width = TrialTimerCharWidth(text[i], digit_width);
    DrawChar(digits, font, text[i], x, width);
    x += width;
  }
}
