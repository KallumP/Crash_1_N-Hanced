#ifndef _LAUNCHER_LEVEL_DOWNLOAD_SECTION_H_
#define _LAUNCHER_LEVEL_DOWNLOAD_SECTION_H_

/*
 * downloading a level shared on mod.io, for the levels tab's Update button and
 * the online levels' Download button
 */

/* downloads the mod.io level id into level_src/ and builds it; name is what the
   download's status calls it */
extern void StartLevelDownload(const char *repo, int id, const char *name);
/* whether a level is downloading, or building once it's downloaded */
extern int IsLevelDownloading(void);
/* whether a download has just finished, so its level can be listed */
extern int UpdateLevelDownload(const char *repo);
extern void StopLevelDownload(void);
/* how the last download went: that it worked, the sign-in it needs, or a line
   saying it's running or why it failed, with its output */
extern void DrawLevelDownloadStatus(const char *repo);

#endif /* _LAUNCHER_LEVEL_DOWNLOAD_SECTION_H_ */
