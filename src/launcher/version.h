#ifndef _LAUNCHER_VERSION_H_
#define _LAUNCHER_VERSION_H_

#ifdef __cplusplus
extern "C" {
#endif

/* whether the launcher was run as Crash_1_N-Hanced --version, to print its version
   (for the release script) instead of opening its window */
extern int IsVersionAsked(int argc, char *argv[]);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_VERSION_H_ */
