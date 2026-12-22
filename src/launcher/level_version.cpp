#include <SDL2/SDL.h>
#include "level_version.h"
#include "newer_release.h"
#include "text_file.h"
#include "pc/release_version.h"

void LevelVersionLabel(const char *cfg, char *label, size_t size) {
  char version[RELEASE_VERSION_MAX];

  if (!LastConfigValue(cfg, "c1x_version", version, sizeof(version))) {
    SDL_snprintf(label, size, "made before v1.9");
    return;
  }
  if (IsDevBuildVersion(version)) {
    SDL_snprintf(label, size, "made on a dev build");
    return;
  }
  SDL_snprintf(label, size, "made on v%s", version);
}
