#include <SDL2/SDL.h>
#include "level_version.h"
#include "newer_release.h"
#include "pc/release_version.h"

#define VERSION_KEY "\"version\""

static const char *SkipSpaces(const char *text) {
  while (SDL_isspace((unsigned char)*text)) { text++; }
  return text;
}

/* the start of the string after text's "version": key, or 0 if it has none */
static const char *VersionValueStart(const char *text) {
  const char *at;

  at = SDL_strstr(text, VERSION_KEY);
  if (!at) { return 0; }
  at = SkipSpaces(at + SDL_strlen(VERSION_KEY));
  if (*at != ':') { return 0; }
  at = SkipSpaces(at + 1);
  if (*at != '"') { return 0; }
  return at + 1;
}

/* the version a level's version file gives, into version; whether it gives one */
static int ParseLevelVersion(const char *file_text, char *version, size_t size) {
  const char *start, *end;
  size_t length;

  start = VersionValueStart(file_text);
  if (!start) { return 0; }
  end = SDL_strchr(start, '"');
  if (!end) { return 0; }
  length = (size_t)(end - start);
  if (length >= size) { return 0; }
  SDL_memcpy(version, start, length);
  version[length] = 0;
  return 1;
}

static void UnknownLabel(char *label, size_t size) {
  SDL_strlcpy(label, "unknown", size);
}

static void ReleaseOrDevLabel(const char *version, char *label, size_t size) {
  if (SDL_strcmp(version, DEV_BUILD_VERSION) == 0) {
    VersionLabel("", 0, label, size);
    return;
  }
  if (!IsReleaseVersion(version)) {
    UnknownLabel(label, size);
    return;
  }
  VersionLabel(version, 0, label, size);
}

void LevelVersionLabel(const char *file_text, char *label, size_t size) {
  char version[RELEASE_VERSION_MAX];

  if (!file_text[0]) {
    SDL_strlcpy(label, "", size);
    return;
  }
  if (!ParseLevelVersion(file_text, version, sizeof(version))) {
    UnknownLabel(label, size);
    return;
  }
  ReleaseOrDevLabel(version, label, size);
}

void LevelVersionTextLabel(const char *text, size_t length, char *label, size_t size) {
  char version[RELEASE_VERSION_MAX];

  if (length == 0) {
    SDL_strlcpy(label, "", size);
    return;
  }
  if (length >= sizeof(version)) {
    UnknownLabel(label, size);
    return;
  }
  SDL_memcpy(version, text, length);
  version[length] = 0;
  ReleaseOrDevLabel(version, label, size);
}
