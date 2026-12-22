#ifndef _PC_RELEASE_VERSION_H_
#define _PC_RELEASE_VERSION_H_

#ifdef __cplusplus
extern "C" {
#endif

/* what a dev build, whose version is "", is kept as in a file, so it isn't
   mistaken for one kept without a version */
#define DEV_BUILD_VERSION "dev"

/* the version the game and launcher were built as for a release, such as "1.3"
   (make C1X_VERSION=1.3, as release.bat does); "" for a build that isn't a release */
extern const char *ReleaseVersion();

/* whether a kept version is a dev build's: DEV_BUILD_VERSION, or "" as replays
   kept it before DEV_BUILD_VERSION was */
extern int IsDevBuildVersion(const char *version);

#ifdef __cplusplus
}
#endif

#endif /* _PC_RELEASE_VERSION_H_ */
