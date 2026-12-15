#ifndef _LAUNCHER_LEVELS_SECTION_H_
#define _LAUNCHER_LEVELS_SECTION_H_

#ifdef __cplusplus
extern "C" {
#endif

extern void LoadLevelsSection(const char *repo);
extern void UpdateLevelsSection(const char *repo);
extern void DrawLevelsSection(const char *repo);
extern void StopLevelsSection(void);

/* asks the level server which downloaded levels have a newer version, in the background */
extern void CheckLevelUpdates(const char *repo);

/* building a level, as the boot level dropdown does for one that isn't built */
extern int IsLevelBuilding(void);
extern int CanBuildLevels(const char *repo);
/* whether it started */
extern int StartLevelBuild(const char *repo, const char *level);
/* how the last build went is no longer shown, as once a download starts after it */
extern void ForgetLevelBuildResult(void);
extern void DrawLevelBuildStatus(void);

/* puts the level called name on the title screen and starts the game, building
   it first if it isn't built or is out of date */
extern void PlayLevel(const char *repo, const char *name);
extern int CanPlayLevel(const char *repo, const char *name);
/* whether the game starts once the level building now is built */
extern int IsPlayingAfterBuild(void);
/* why the build Play started didn't start the game, or "" */
extern const char *PlayBuildProblem(void);

/* whether you have the online level id, downloaded; and whether a newer version of it is online */
extern int HasOnlineLevel(int id);
extern int HasOnlineLevelUpdate(int id);
/* whether your own levels have one in folder, as they do a level you uploaded */
extern int HasOwnLevelIn(const char *folder);
/* while the levels are checked for updates, those found before may be out of date */
extern int IsCheckingLevelUpdates(void);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_LEVELS_SECTION_H_ */
