#ifndef _PC_FULLSCREEN_H_
#define _PC_FULLSCREEN_H_

#include <SDL2/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* whether the key, pressed with the modifiers mod held, switches fullscreen on or off */
extern int IsFullscreenToggle(SDL_Scancode key, Uint16 mod);

#ifdef __cplusplus
}
#endif

#endif /* _PC_FULLSCREEN_H_ */
