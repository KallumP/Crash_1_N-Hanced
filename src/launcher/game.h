#ifndef _LAUNCHER_GAME_H_
#define _LAUNCHER_GAME_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
#define GAME_FILE_NAME "Crash_1_N-Hanced_game.exe"
#else
#define GAME_FILE_NAME "Crash_1_N-Hanced_game"
#endif

extern void GamePath(const char *repo, char *path, size_t size);
extern int IsGameBuilt(const char *repo);
extern int StartGame(const char *repo);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_GAME_H_ */
