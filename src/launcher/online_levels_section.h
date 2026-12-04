#ifndef _LAUNCHER_ONLINE_LEVELS_SECTION_H_
#define _LAUNCHER_ONLINE_LEVELS_SECTION_H_

/* the levels tab's levels on mod.io, to download into level_src/, and the
   downloaded levels with a newer file there */
extern void UpdateOnlineLevelsSection(const char *repo);
extern void DrawOnlineLevelsSection(const char *repo);
extern void StopOnlineLevelsSection(void);

/* whether a level is downloading, or building once it's downloaded */
extern int IsLevelDownloading(void);
/* the mod.io id of the newer file of the level called name, or 0 if it has none */
extern int LevelUpdateIdOf(const char *name);
/* whether a level can be downloaded now: nothing else is listing or downloading,
   and levels can be built */
extern int CanDownloadLevels(const char *repo);
/* downloads the mod.io level id over the level titled title, and builds it */
extern void StartLevelUpdate(const char *repo, int id, const char *title);

#endif /* _LAUNCHER_ONLINE_LEVELS_SECTION_H_ */
