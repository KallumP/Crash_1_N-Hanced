#ifndef _PC_REPLAY_SPEED_H_
#define _PC_REPLAY_SPEED_H_

#include <stddef.h>
#include <stdint.h>
#include <SDL2/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* whether key sets a replay's speed, and the speed in *speed as replay_speed
   reads it: times normal speed, or 0 for as fast as possible */
extern int ReplaySpeedKey(SDL_Scancode key, uint32_t *speed);

/* what a key going down does, with or without a replay playing */
typedef enum {
  REPLAY_KEY_FOR_GAME,   /* the game's, as every key is when no replay plays */
  REPLAY_KEY_SETS_SPEED, /* sets the playing replay's speed to *speed */
  REPLAY_KEY_HELD,       /* a speed key held down: the replay's, setting nothing again */
} replay_key;

extern replay_key ReplayKeyPress(int replaying, SDL_Scancode key, int repeat, uint32_t *speed);

/* a replay's speed as its label shows it, like 4x, or max for as fast as possible */
extern void ReplaySpeedText(uint32_t speed, char *text, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _PC_REPLAY_SPEED_H_ */
