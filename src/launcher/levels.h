#ifndef _LAUNCHER_LEVELS_H_
#define _LAUNCHER_LEVELS_H_

#include "pc/boot_level.h"
#include "level_title.h"
#include "level_version.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CUSTOM_LEVELS_MAX 128

/* where a custom level is from, which the launcher lists them under, in this order */
typedef enum {
  LEVEL_COMES_WITH_C1X, /* level_src/included_levels.txt lists it */
  LEVEL_DOWNLOADED,     /* its source's .online_level.json notes the online level */
  LEVEL_OWN,            /* anything else: made, or added by hand, by the player */
} level_kind;

/* the custom levels: those built to build/levels/, which the game can boot
   into, and the level sources in level_src/ (a folder with a map) */
typedef struct {
  int count;
  /* its name: its folder's, and what boot_level says */
  char names[CUSTOM_LEVELS_MAX][SETTINGS_BOOT_LEVEL_MAX+1];
  char titles[CUSTOM_LEVELS_MAX][LEVEL_TITLE_MAX]; /* what the launcher shows it as */
  char version_labels[CUSTOM_LEVELS_MAX][LEVEL_VERSION_LABEL_MAX]; /* made on, or "" without a source */
  int built[CUSTOM_LEVELS_MAX];
  int has_source[CUSTOM_LEVELS_MAX]; /* a folder in level_src/ with a map */
  int out_of_date[CUSTOM_LEVELS_MAX]; /* built, but a source was saved since */
  level_kind kinds[CUSTOM_LEVELS_MAX];
  int online_ids[CUSTOM_LEVELS_MAX]; /* the online level it was downloaded from, or 0 */
  /* its place among the levels that come with c1x, which they're listed in */
  int included_ranks[CUSTOM_LEVELS_MAX];
} custom_levels;

/* the repo's custom levels by kind: those that come with c1x, in the order
   level_src/included_levels.txt lists them, then those downloaded and
   then the player's own, each by title */
extern void ListCustomLevels(const char *repo, custom_levels *levels);
extern int FindCustomLevel(const custom_levels *levels, const char *name);
/* the index of the level downloaded from the online level id, or -1 if there's none */
extern int FindDownloadedLevel(const custom_levels *levels, int id);

extern int IsOwnLevel(const custom_levels *levels, const char *folder);

/* the title of the section the launcher lists levels of kind under */
extern const char *LevelKindTitle(level_kind kind);

/* whether the level at index is the first of its kind, so starts its section */
extern int StartsLevelKind(const custom_levels *levels, int index);

/* "built", "not built" or "out of date", for the levels tab */
extern const char *CustomLevelStatus(const custom_levels *levels, int index);

/* "Build", or "Rebuild" for a level that's built, for its button */
extern const char *BuildButtonLabel(const custom_levels *levels, int index);

/* whether the level isn't built, or is out of date, so it's built before it's played */
extern int NeedsBuildBeforePlay(const custom_levels *levels, int index);

/* whether another level has the same title as the one at index */
extern int SharesTitle(const custom_levels *levels, int index);

/* deletes the level called name: its source folder in level_src/, with all
   that's in it, and its built files; whether it's all gone */
extern int DeleteCustomLevel(const char *repo, const char *name);

/* level_src/ as a file:// url, for opening it in the file browser */
extern void LevelSourcesFolderUrl(const char *repo, char *url, size_t size);

/* the level's title, saying if it isn't built, as the launcher lists it */
extern void CustomLevelLabel(const custom_levels *levels, int index, char *label, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_LEVELS_H_ */
