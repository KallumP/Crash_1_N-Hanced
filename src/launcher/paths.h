#ifndef _LAUNCHER_PATHS_H_
#define _LAUNCHER_PATHS_H_

#include <stddef.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PATH_MAX_LEN 1024

#ifdef _WIN32
#define LAUNCHER_FILE_NAME "Crash_1_N-Hanced.exe"
#define LAUNCHER_NEXT_FILE_NAME "Crash_1_N-Hanced.exe" /* a later version's launcher may be named this */
#else
#define LAUNCHER_FILE_NAME "Crash_1_N-Hanced"
#define LAUNCHER_NEXT_FILE_NAME "Crash_1_N-Hanced"
#endif

extern void RepoFolderFromLauncherFolder(const char *launcher_folder, char *repo, size_t size);
extern void JoinPath(char *path, size_t size, const char *folder, const char *name);
extern int FindRepoFolder(char *repo, size_t size);

/* when the launcher in repo was built: its file's modified time, or 0 if it can't tell */
extern time_t LauncherBuiltTime(const char *repo);

/* the place in paths of the first that's a file there, or -1 if none are */
extern int FirstFileThere(const char **paths, int count);
extern int IsFileThere(const char *path);
extern int IsFolder(const char *path);
/* fine if it's already there */
extern void MakeFolder(const char *path);
/* whether a folder entry's name is "." or "..", which a walk of the folder skips */
extern int IsDotEntry(const char *name);
/* removes the file or folder at path, with everything in it; one that isn't there is
   gone already. a link is removed itself, never what it points to */
extern int RemoveFileTree(const char *path);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_PATHS_H_ */
