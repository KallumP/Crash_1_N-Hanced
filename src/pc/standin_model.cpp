#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin_model.h"

#define LEVEL_SEPARATOR '@'
#define SPRITE_SEPARATOR '#'
#define LEVEL_DIGITS_MAX 2
#define GAME_SEPARATOR ':' /* after a game's name: Si12V@c3:02 */
#define ANGEL_CRASH "CdA0V@c2:03" /* crash 2's, with wings */
#define CRASH_2S_CRASH "Cr10V@c2:20"
#define SEQUEL_CRASH_ANIM "Cr10V" /* crash himself, in crash 2 and in 3 */

static int IsNameLetter(char c) {
  return SDL_isalnum(c) || c == '_' || c == '!';
}

static int IsEntryName(const char *name, size_t length, char suffix) {
  size_t i;

  if (length != STANDIN_NAME_LENGTH || name[length-1] != suffix) { return 0; }
  for (i=0;i<length;i++) {
    if (!IsNameLetter(name[i])) { return 0; }
  }
  return 1;
}

static int ParseLevel(const char *digits, uint32_t *lid) {
  char *end;
  unsigned long value;

  if (*digits == 0 || strlen(digits) > LEVEL_DIGITS_MAX || !SDL_isxdigit(digits[0])) { return 0; }
  value = strtoul(digits, &end, 16);
  if (*end != 0 || value == 0 || value > LID_GAMEWIN) { return 0; }
  if (value == LID_TEST) { return 0; } /* a custom level's id: whichever one is loaded */
  *lid = value;
  return 1;
}

/* crash 2's or 3's level file number, after its game's name (c2:, c3:) */
static int ParseSequelLevel(const char *value, int *game, uint32_t *lid) {
  const char *digits;
  char *end;
  unsigned long level;

  if (SDL_tolower(value[0]) != 'c' || (value[1] != '2' && value[1] != '3')) { return 0; }
  if (value[2] != GAME_SEPARATOR) { return 0; }
  digits = value + 3;
  if (*digits == 0 || strlen(digits) > LEVEL_DIGITS_MAX || !SDL_isxdigit(digits[0])) { return 0; }
  level = strtoul(digits, &end, 16);
  if (*end != 0 || level == 0) { return 0; }
  *game = value[1] - '0';
  *lid = level;
  return 1;
}

/* crash 1's level, or crash 2's or 3's */
static int ParseGameLevel(const char *value, int *game, uint32_t *lid) {
  if (ParseSequelLevel(value, game, lid)) { return 1; }
  *game = STANDIN_CRASH_1;
  return ParseLevel(value, lid);
}

/* the digits from start to end: 0 to STANDIN_SPRITE_MAX */
static int ParseSprite(const char *start, const char *end, int *sprite) {
  const char *c;
  int value;

  if (start == end || end - start > 2) { return 0; }
  for (c=start, value=0;c<end;c++) {
    if (!SDL_isdigit(*c)) { return 0; }
    value = value*10 + (*c - '0');
  }
  *sprite = value;
  return 1;
}

/* an animation (BD10V), or an object's code and which of its animations (FruiC#0), up to end */
static int ParseName(const char *value, const char *end, int *sprite) {
  const char *hash;

  hash = static_cast<const char*>(memchr(value, SPRITE_SEPARATOR, end - value));
  if (!hash) {
    *sprite = STANDIN_NO_SPRITE;
    return IsEntryName(value, end - value, STANDIN_ANIM_SUFFIX);
  }
  return IsEntryName(value, hash - value, STANDIN_CODE_SUFFIX) && ParseSprite(hash + 1, end, sprite);
}

/* "crash", or a model or sprite and the level it's from: "BD10V@09", "FruiC#0@09", or a model of crash 2's or 3's:
   "Si12V@c3:02"; returns 0 for anything else */
int StandInParseModel(const char *value, player_model *model) {
  const char *separator;
  uint32_t lid;
  int sprite, game;

  if (SDL_strcasecmp(value, "crash") == 0) {
    model->anim[0] = 0;
    model->lid = 0;
    model->sprite = STANDIN_NO_SPRITE;
    model->game = STANDIN_CRASH_1;
    return 1;
  }
  separator = strchr(value, LEVEL_SEPARATOR);
  if (!separator || !ParseName(value, separator, &sprite) || !ParseGameLevel(separator + 1, &game, &lid)) {
    return 0;
  }
  if (game != STANDIN_CRASH_1 && sprite != STANDIN_NO_SPRITE) { return 0; } /* only crash 1's sprites are drawn */
  memcpy(model->anim, value, STANDIN_NAME_LENGTH);
  model->anim[STANDIN_NAME_LENGTH] = 0;
  model->lid = lid;
  model->sprite = sprite;
  model->game = game;
  return 1;
}

void StandInFormatModel(const player_model *model, char value[STANDIN_VALUE_MAX]) {
  if (StandInIsCrash(model))
    SDL_snprintf(value, STANDIN_VALUE_MAX, "crash");
  else if (StandInIsSequel(model))
    SDL_snprintf(value, STANDIN_VALUE_MAX, "%s%cc%d%c%02x", model->anim, LEVEL_SEPARATOR, model->game, GAME_SEPARATOR,
      model->lid);
  else if (StandInIsSprite(model))
    SDL_snprintf(value, STANDIN_VALUE_MAX, "%s%c%d%c%02x", model->anim, SPRITE_SEPARATOR, model->sprite,
      LEVEL_SEPARATOR, model->lid);
  else
    SDL_snprintf(value, STANDIN_VALUE_MAX, "%s%c%02x", model->anim, LEVEL_SEPARATOR, model->lid);
}

int StandInIsSprite(const player_model *model) {
  return !StandInIsCrash(model) && model->sprite != STANDIN_NO_SPRITE;
}

int StandInModelsEqual(const player_model *a, const player_model *b) {
  return SDL_strcmp(a->anim, b->anim) == 0 && a->lid == b->lid && a->sprite == b->sprite && a->game == b->game;
}

/* one of crash 2's or 3's */
int StandInIsSequel(const player_model *model) {
  return model->game == STANDIN_CRASH_2 || model->game == STANDIN_CRASH_3;
}

/* its level file, from the repo's folder, where the launcher extracts the player's disc */
void StandInSequelLevelPath(const player_model *model, char *path, size_t size) {
  SDL_snprintf(path, size, "streams/crash%d/s%07x.nsf", model->game, model->lid);
}

int StandInIsCrash(const player_model *model) {
  return model->anim[0] == 0;
}

/* what a player is drawn as while he slides: crash 1's crash has no slide of his own */
player_model StandInSlideModel(const player_model *own) {
  player_model crash_2s;

  if (!StandInIsCrash(own)) { return *own; }
  StandInParseModel(CRASH_2S_CRASH, &crash_2s);
  return crash_2s;
}

/* any of the three games' */
static int IsAnyCrash(const player_model *model) {
  return StandInIsCrash(model) || (StandInIsSequel(model) && SDL_strcmp(model->anim, SEQUEL_CRASH_ANIM) == 0);
}

/* what a player waiting to respawn in co-op is drawn as */
player_model StandInGhostModel(const player_model *own) {
  player_model angel;

  if (!IsAnyCrash(own)) { return *own; }
  StandInParseModel(ANGEL_CRASH, &angel);
  return angel;
}
