/*
 * setting a replay's speed with a number key while it plays
 */
#include "replay_speed.h"

int ReplaySpeedKey(SDL_Scancode key, uint32_t *speed) {
  if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_9) {
    *speed = key - SDL_SCANCODE_1 + 1;
    return 1;
  }
  if (key == SDL_SCANCODE_0) {
    *speed = 0;
    return 1;
  }
  return 0;
}
