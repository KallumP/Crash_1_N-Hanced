#ifndef _LAUNCHER_ONLINE_LEVELS_SECTION_H_
#define _LAUNCHER_ONLINE_LEVELS_SECTION_H_

/* the levels tab's levels on mod.io, to download into level_src/ */
extern void UpdateOnlineLevelsSection(const char *repo);
extern void DrawOnlineLevelsSection(const char *repo);
extern void StopOnlineLevelsSection(void);

/* whether a level is downloading, or building once it's downloaded */
extern int IsLevelDownloading(void);

#endif /* _LAUNCHER_ONLINE_LEVELS_SECTION_H_ */
