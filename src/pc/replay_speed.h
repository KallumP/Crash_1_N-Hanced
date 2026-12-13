#ifndef _PC_REPLAY_SPEED_H_
#define _PC_REPLAY_SPEED_H_

#include <stdint.h>
#include <SDL2/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* whether key sets a replay's speed, and the speed in *speed as replay_speed
   reads it: times normal speed, or 0 for as fast as possible */
extern int ReplaySpeedKey(SDL_Scancode key, uint32_t *speed);

#ifdef __cplusplus
}
#endif

#endif /* _PC_REPLAY_SPEED_H_ */
