#ifndef _LAUNCHER_CONTROLS_FILE_H_
#define _LAUNCHER_CONTROLS_FILE_H_

#include "pc/controls.h"

#define BUTTON_KEYS_MAX 4
#define BUTTON_PADS_MAX BUTTON_KEYS_MAX

/* each button's keys and controller buttons (see pc/gamepad.h), in pad_button_names' order */
typedef struct {
  /* each player's keys; player two's are the "p2 " lines */
  int key_count[PAD_PLAYER_COUNT][PAD_BUTTON_COUNT];
  SDL_Scancode keys[PAD_PLAYER_COUNT][PAD_BUTTON_COUNT][BUTTON_KEYS_MAX];
  int pad_count[PAD_BUTTON_COUNT];
  int pads[PAD_BUTTON_COUNT][BUTTON_PADS_MAX];
} launcher_controls;

#ifdef __cplusplus
extern "C" {
#endif

extern int FindPadButton(const char *name);
extern void ResetControls(launcher_controls *c);
extern int ReadControlsFile(const char *path, launcher_controls *c);
extern char *SetButtonLines(const char *text, const char *name, const SDL_Scancode *keys,
  int count);
extern char *SetButtonPadLines(const char *text, const char *name, const int *pads, int count);
extern int SaveControlsFile(const char *path, const char *example_path,
  const launcher_controls *c);
extern int AreControlsEqual(const launcher_controls *a, const launcher_controls *b);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_CONTROLS_FILE_H_ */
