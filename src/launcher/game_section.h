#ifndef _LAUNCHER_GAME_SECTION_H_
#define _LAUNCHER_GAME_SECTION_H_

#ifdef __cplusplus
extern "C" {
#endif

extern void LoadGameSection(const char *repo);
extern void DrawGameSection(const char *repo);

/* whether the game can start: it's built, has its files, and no level is building */
extern int CanStartGame(const char *repo);
/* saves the settings and controls, then starts the game, as the main Play does */
extern void SaveAndStartGame(const char *repo);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_GAME_SECTION_H_ */
