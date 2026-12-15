#ifndef _LAUNCHER_ONLINE_LEVELS_H_
#define _LAUNCHER_ONLINE_LEVELS_H_

/*
 * the levels players have shared online, listed and downloaded by c1x's
 * tools (tools.h: c1x_tools list-online-levels and download-level)
 */
#include <stddef.h>
#include <time.h>
#include "days.h"
#include "pc/boot_level.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ONLINE_LEVELS_MAX 100
/* how many most downloaded levels the tools list without a search. levelServer.ts has
   the same number, and one of its tests checks the two are the same */
#define TOP_LEVELS 10
/* an author's or name's text, with room for its terminating 0; longer is cut short */
#define ONLINE_LEVEL_TEXT_MAX 64
/* a search's text, with room for its terminating 0 */
#define ONLINE_SEARCH_MAX ONLINE_LEVEL_TEXT_MAX

typedef struct {
  int count;
  int ids[ONLINE_LEVELS_MAX]; /* each level's online id */
  char authors[ONLINE_LEVELS_MAX][ONLINE_LEVEL_TEXT_MAX];
  char names[ONLINE_LEVELS_MAX][ONLINE_LEVEL_TEXT_MAX];
  int downloads[ONLINE_LEVELS_MAX];
  char updated[ONLINE_LEVELS_MAX][DAY_TEXT_MAX];
  /* the folder of each level the signed-in player uploaded, or "" */
  char your_folders[ONLINE_LEVELS_MAX][SETTINGS_BOOT_LEVEL_MAX+1];
} online_levels;

/* whether c can be in a search: a letter, number, space, - or _. the search goes
   on the tools' command line as it is, so nothing a shell would read can be, and
   into the level server's name filter, so neither can its wildcards (* and %) */
extern int IsSearchCharacter(int c);

/* search, trimmed and with one space between its words, into tidy (size long),
   as the tools read it, each word an argument of their command; only spaces is "" */
extern void TidySearch(const char *search, char *tidy, size_t size);

/* the command listing the top online levels for name "", or those with name in
   theirs (run in repo); 0 if name has a character a search can't, or is too long,
   or the tools' path can't be quoted */
extern int ListOnlineLevelsCommand(const char *repo, const char *name, char *command,
  size_t size);

/* the command downloading a level into level_src/ and building it (run in repo);
   0 if the tools' path can't be quoted */
extern int DownloadLevelCommand(const char *repo, int id, char *command, size_t size);

/* the levels in the list's output, which has a line for each:
     online level: <id>\t<author>\t<name>\t<downloads>\t<YYYY-MM-DD>[\t<folder>]
   the folder only for a level the signed-in player uploaded. a line not all there
   yet (the output is read while the list runs) is left out */
extern void FindOnlineLevels(const char *output, online_levels *levels);

/* when the player's sign-in (for sharing levels) was saved, or 0 if they're signed out */
extern time_t SignInStamp(const char *repo);

/* whether a download's output says its level downloaded, which it does before
   building it, so a download that failed after this only failed to build */
extern int DidLevelDownload(const char *output);

/* the folder in level_src/ a download's output says its level went into (size
   long), or "" if it doesn't say, or the folder's too long to fit */
extern void DownloadedFolder(const char *output, char *folder, size_t size);

/* why the download of the level called name failed, in a line, from its output:
   it didn't download, or it did and didn't build, which it can't without the
   game's files */
extern void LevelDownloadFailure(const char *output, const char *name,
  int has_game_files, char *text, size_t size);

/* whether a failed download's output says more than its failure's line: a level
   that downloaded with no game's files to build it from only says that again */
extern int IsDownloadOutputWorthShowing(const char *output, int has_game_files);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_ONLINE_LEVELS_H_ */
