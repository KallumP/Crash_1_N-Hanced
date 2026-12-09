#ifndef _LAUNCHER_LEVELS_SECTION_H_
#define _LAUNCHER_LEVELS_SECTION_H_

extern void LoadLevelsSection(const char *repo);
extern void UpdateLevelsSection(const char *repo);
extern void DrawLevelsSection(const char *repo);
extern void StopLevelsSection(void);

/* asks the level server which downloaded levels have a newer version, in the background */
extern void CheckLevelUpdates(const char *repo);

/* building a level, as the boot level dropdown does for one that isn't built */
extern int IsLevelBuilding(void);
extern int CanBuildLevels(const char *repo);
extern void StartLevelBuild(const char *repo, const char *level);
extern void DrawLevelBuildStatus(void);

/* whether you have the online level id, downloaded; and whether a newer version of it is online */
extern int HasOnlineLevel(int id);
extern int HasOnlineLevelUpdate(int id);
/* while the levels are checked for updates, those found before may be out of date */
extern int IsCheckingLevelUpdates(void);

#endif /* _LAUNCHER_LEVELS_SECTION_H_ */
