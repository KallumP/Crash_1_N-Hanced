/*
 * the launcher's --version flag, which the release script reads (see
 * doc/releasing.md)
 */
#include <SDL2/SDL.h>
#include "version.h"

int IsVersionAsked(int argc, const char *const argv[]) {
  return argc == 2 && SDL_strcmp(argv[1], "--version") == 0;
}
