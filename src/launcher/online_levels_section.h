#ifndef _LAUNCHER_ONLINE_LEVELS_SECTION_H_
#define _LAUNCHER_ONLINE_LEVELS_SECTION_H_

/* the levels tab's levels on mod.io, to download into level_src/ */
extern void UpdateOnlineLevelsSection(const char *repo);
extern void DrawOnlineLevelsSection(const char *repo);
extern void StopOnlineLevelsSection(void);

/* whether a level is downloading, or building once it's downloaded */
extern int IsLevelDownloading(void);
/* downloading a level, as the levels tab's Update button does for one with a
   newer file on mod.io; name is what the download's status calls it */
extern int CanDownloadLevels(const char *repo);
extern void StartLevelDownload(const char *repo, int id, const char *name);
/* how the last download went: that it worked, the sign-in it needs, or a line
   saying it's running or why it failed, with its output */
extern void DrawLevelDownloadStatus(const char *repo);

#endif /* _LAUNCHER_ONLINE_LEVELS_SECTION_H_ */
