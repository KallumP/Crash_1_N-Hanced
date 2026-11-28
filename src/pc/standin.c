#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "standin.h"

#define LEVEL_SEPARATOR '@'
#define LEVEL_DIGITS_MAX 2

static int IsNameLetter(char c) {
  return SDL_isalnum(c) || c == '_' || c == '!';
}

static int IsAnimName(const char *name, size_t length) {
  size_t i;

  if (length != STANDIN_NAME_LENGTH || name[length-1] != STANDIN_ANIM_SUFFIX) { return 0; }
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
  *lid = value;
  return 1;
}

/* "crash", or an animation and the level it's from: "BD10V@09"; returns 0 for anything else */
int StandInParseModel(const char *value, player_model *model) {
  const char *separator;
  uint32_t lid;

  if (SDL_strcasecmp(value, "crash") == 0) {
    model->anim[0] = 0;
    model->lid = 0;
    return 1;
  }
  separator = strchr(value, LEVEL_SEPARATOR);
  if (!separator || !IsAnimName(value, separator - value) || !ParseLevel(separator + 1, &lid)) { return 0; }
  memcpy(model->anim, value, STANDIN_NAME_LENGTH);
  model->anim[STANDIN_NAME_LENGTH] = 0;
  model->lid = lid;
  return 1;
}

int StandInIsCrash(const player_model *model) {
  return model->anim[0] == 0;
}

int StandInLinkTextures(tgeo_header *header, standin_probe probe) { return 0; }
