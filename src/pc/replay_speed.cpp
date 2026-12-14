/*
 * setting a replay's speed with a number key while it plays
 */
#include "replay_speed.h"

/* the digit key types, on the number row or the number pad; -1 if it isn't one */
static int DigitOf(SDL_Scancode key) {
  if (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_9) { return key - SDL_SCANCODE_1 + 1; }
  if (key >= SDL_SCANCODE_KP_1 && key <= SDL_SCANCODE_KP_9) { return key - SDL_SCANCODE_KP_1 + 1; }
  if (key == SDL_SCANCODE_0 || key == SDL_SCANCODE_KP_0) { return 0; }
  return -1;
}

int ReplaySpeedKey(SDL_Scancode key, uint32_t *speed) {
  int digit;

  digit = DigitOf(key);
  if (digit < 0) { return 0; }
  *speed = digit;
  return 1;
}

replay_key ReplayKeyPress(int replaying, SDL_Scancode key, int repeat, uint32_t *speed) {
  uint32_t key_speed;

  if (!replaying || !ReplaySpeedKey(key, &key_speed)) { return REPLAY_KEY_FOR_GAME; }
  if (repeat) { return REPLAY_KEY_HELD; }
  *speed = key_speed;
  return REPLAY_KEY_SETS_SPEED;
}

void ReplaySpeedText(uint32_t speed, char *text, size_t size) {
  if (!speed) {
    SDL_strlcpy(text, "max", size);
    return;
  }
  SDL_snprintf(text, size, "%ux", static_cast<unsigned>(speed));
}
