#ifndef _LAUNCHER_STREAMS_H_
#define _LAUNCHER_STREAMS_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define STREAM_FILE_COUNT 88 /* an .nsd and an .nsf for each of the game's 44 levels */
#define STREAM_FILE_NAME_MAX 16

/* the game's files missing from streams/ */
typedef struct {
  int count;
  char names[STREAM_FILE_COUNT][STREAM_FILE_NAME_MAX];
} stream_files;

extern void StreamFileName(int level_id, const char *extension, char *name, size_t size);
extern void ListMissingStreamFiles(const char *repo, stream_files *missing);

/* whether streams/ has Jungle Rollers' .nsd, which every custom level is built
   from (the level build stops without it: buildLevel.ts). baseLevel.ts names the
   same level, and one of the tools' tests checks the two are the same */
extern int IsBaseLevelThere(const char *repo);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_STREAMS_H_ */
