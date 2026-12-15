#ifndef _LAUNCHER_LEVEL_DOWNLOAD_SECTION_H_
#define _LAUNCHER_LEVEL_DOWNLOAD_SECTION_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * downloading a level shared online, for the levels tab's Update button and
 * the online levels' Download button
 */

/* downloads the online level id into level_src/ and builds it; name is what the
   download's status calls it */
extern void StartLevelDownload(const char *repo, int id, const char *name);
/* whether a level is downloading, or building once it's downloaded */
extern int IsLevelDownloading(void);
/* whether the online level id is the one downloading, or building once it's downloaded */
extern int IsDownloadingLevel(int id);
/* whether a download has just finished, so its level can be listed */
extern int UpdateLevelDownload(void);
extern void StopLevelDownload(void);
/* how the last download went is no longer shown, as once a build starts after it */
extern void ForgetLevelDownloadResult(void);
/* how the last download went is no longer shown if it was of the online level id,
   or into folder, as once its level's deleted */
extern void ForgetLevelDownload(int id, const char *folder);
/* how the last download went, once it's finished: that it worked, or why it
   failed, with its output */
extern void DrawLevelDownloadStatus(void);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_LEVEL_DOWNLOAD_SECTION_H_ */
