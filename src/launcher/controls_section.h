#ifndef _LAUNCHER_CONTROLS_SECTION_H_
#define _LAUNCHER_CONTROLS_SECTION_H_

#include <SDL2/SDL_scancode.h>

#ifdef __cplusplus
extern "C" {
#endif

extern void LoadControlsSection(const char *repo);
extern int SaveControlsSection(const char *repo);
extern int TakeControlsKeyPress(SDL_Scancode code);
extern int TakeControlsPadPress(int control);
extern void DrawControlsSection(const char *repo);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_CONTROLS_SECTION_H_ */
