/*
 * the custom levels: those built to build/levels/ (a .nsd and .nsf each),
 * and the level sources in level_src/ (a folder holding a map, a .obj) that
 * can be built, for the launcher's levels tab and boot_level dropdown
 */
#include <SDL2/SDL.h>
#include <dirent.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include "levels.h"
#include "pc/settings.h"
#include "help.h"
#include "paths.h"
#include "text_file.h"
#include "level_version.h"

/* whether name is one boot_level takes, by the game's own rules */
static int IsBootableName(const char *name) {
  char line[64];
  pc_settings s;

  SDL_snprintf(line, sizeof(line), "boot_level = %s", name);
  return SettingsParseLine(line, &s) == 1;
}

static int HasExtension(const char *file_name, const char *extension) {
  size_t len = SDL_strlen(file_name);
  size_t extension_len = SDL_strlen(extension);

  if (len <= extension_len) { return 0; }
  return SDL_strcasecmp(file_name + len - extension_len, extension) == 0;
}

/* the level name of a .nsd file's name into name; returns 0 if it isn't one */
static int LevelNameOfFile(const char *file_name, char *name, size_t size) {
  size_t len = SDL_strlen(file_name);

  if (!HasExtension(file_name, ".nsd") || len - 4 >= size) { return 0; }
  SDL_memcpy(name, file_name, len - 4);
  name[len - 4] = 0;
  return IsBootableName(name);
}

/* whether folder holds a map (a .obj); 0 if it isn't a folder */
static int HoldsMap(const char *folder) {
  DIR *dir = opendir(folder);
  struct dirent *entry;
  int found = 0;

  if (!dir) { return 0; }
  while (!found && (entry = readdir(dir))) { found = HasExtension(entry->d_name, ".obj"); }
  closedir(dir);
  return found;
}

/* name's index, added if it isn't there yet, or -1 if there's no room for it */
static int AddLevel(custom_levels *levels, const char *name) {
  int at = FindCustomLevel(levels, name);

  if (at >= 0) { return at; }
  if (levels->count >= CUSTOM_LEVELS_MAX) { return -1; }
  at = levels->count++;
  SDL_strlcpy(levels->names[at], name, sizeof(levels->names[0]));
  levels->built[at] = 0;
  levels->has_source[at] = 0;
  return at;
}

static void AddBuiltLevels(const char *folder, custom_levels *levels) {
  DIR *dir = opendir(folder);
  struct dirent *entry;
  char name[SETTINGS_BOOT_LEVEL_MAX+1];
  int at;

  if (!dir) { return; }
  while ((entry = readdir(dir))) {
    if (!LevelNameOfFile(entry->d_name, name, sizeof(name))) { continue; }
    at = AddLevel(levels, name);
    if (at >= 0) { levels->built[at] = 1; }
  }
  closedir(dir);
}

static int IsLevelSource(const char *sources, const char *name) {
  char folder[PATH_MAX_LEN];

  if (name[0] == '.' || SDL_strlen(name) > SETTINGS_BOOT_LEVEL_MAX) { return 0; }
  if (!IsBootableName(name)) { return 0; }
  JoinPath(folder, sizeof(folder), sources, name);
  return HoldsMap(folder);
}

static void AddLevelSources(const char *sources, custom_levels *levels) {
  DIR *dir = opendir(sources);
  struct dirent *entry;
  int at;

  if (!dir) { return; }
  while ((entry = readdir(dir))) {
    if (!IsLevelSource(sources, entry->d_name)) { continue; }
    at = AddLevel(levels, entry->d_name);
    if (at >= 0) { levels->has_source[at] = 1; }
  }
  closedir(dir);
}

/* the levels that come with c1x, in the order they're listed: a folder a line */
#define INCLUDED_LEVELS_FILE "level_src/included_levels.txt"
/* the rank of a level that doesn't come with c1x: after all that do */
#define NOT_INCLUDED CUSTOM_LEVELS_MAX

typedef struct {
  char name[SETTINGS_BOOT_LEVEL_MAX+1];
  char title[LEVEL_TITLE_MAX];
  int built;
  int has_source;
  level_kind kind;
  int online_id;
  int rank; /* its place among the levels that come with c1x, or NOT_INCLUDED */
} custom_level;

static const char *const LEVEL_KIND_TITLES[] = {
  "Comes with Crash 1 N-Hanced",
  "Downloaded",
  "Your own",
};

/* 0 is the id of a level that wasn't downloaded, so it finds none */
int FindDownloadedLevel(const custom_levels *levels, int id) {
  int i;

  if (id <= 0) { return -1; }
  for (i = 0; i < levels->count; i++) {
    if (levels->online_ids[i] == id) { return i; }
  }
  return -1;
}

int IsOwnLevel(const custom_levels *levels, const char *folder) {
  int index;

  index = FindCustomLevel(levels, folder);
  return index >= 0 && levels->has_source[index] && levels->kinds[index] == LEVEL_OWN;
}

const char *LevelKindTitle(level_kind kind) {
  return LEVEL_KIND_TITLES[kind];
}

int StartsLevelKind(const custom_levels *levels, int index) {
  return index == 0 || levels->kinds[index - 1] != levels->kinds[index];
}

/* in the order levels.h gives; levels with the same title go by folder name */
static int CompareLevels(const void *a, const void *b) {
  const custom_level *first, *second;
  int by_title;

  first = static_cast<const custom_level *>(a);
  second = static_cast<const custom_level *>(b);
  if (first->kind != second->kind) { return (int)first->kind - (int)second->kind; }
  if (first->rank != second->rank) { return first->rank - second->rank; }
  by_title = SDL_strcasecmp(first->title, second->title);
  if (by_title) { return by_title; }
  return SDL_strcmp(first->name, second->name);
}

/* name's place among the levels included_levels.txt's text, included, lists; or
   NOT_INCLUDED if it doesn't list it. lines starting with # say what it is */
static int IncludedRank(const char *included, const char *name) {
  const char *line, *next, *end;
  size_t length;
  int rank;

  rank = 0;
  for (line = included; *line; line = next) {
    end = EndOfLine(line, &next);
    length = (size_t)(end - line);
    if (length == 0 || line[0] == '#') { continue; }
    if (length == SDL_strlen(name) && SDL_strncmp(line, name, length) == 0) {
      return rank;
    }
    rank++;
  }
  return NOT_INCLUDED;
}

/* levelNote.ts writes the note, and a test checks the two are the same */
#define LEVEL_NOTE ".online_level.json"
#define LEVEL_NOTE_ID_KEY "\"levelId\":"

/* level_src/<name>, then /<inside> if inside isn't "" */
static void LevelSourcePath(const char *repo, const char *name, const char *inside, char *path,
  size_t size) {
  char file[SETTINGS_BOOT_LEVEL_MAX + PATH_MAX_LEN];

  SDL_snprintf(file, sizeof(file), "level_src/%s%s%s", name, inside[0] ? "/" : "", inside);
  JoinPath(path, size, repo, file);
}

static void BuiltLevelPath(const char *repo, const char *name, const char *extension, char *path,
  size_t size) {
  char file[SETTINGS_BOOT_LEVEL_MAX + 32];

  SDL_snprintf(file, sizeof(file), "build/levels/%s%s", name, extension);
  JoinPath(path, size, repo, file);
}

/* the online level the level source called name was downloaded from, as its
   .online_level.json notes, or 0 if it wasn't */
static int OnlineLevelIdOf(const char *repo, const char *name) {
  char path[PATH_MAX_LEN];
  char *note, *key;
  int id;

  LevelSourcePath(repo, name, LEVEL_NOTE, path, sizeof(path));
  note = ReadWholeFileOrEmpty(path);
  key = SDL_strstr(note, LEVEL_NOTE_ID_KEY);
  id = key ? SDL_atoi(key + SDL_strlen(LEVEL_NOTE_ID_KEY)) : 0;
  SDL_free(note);
  return id;
}

static level_kind KindOfLevel(int rank, int downloaded) {
  if (rank != NOT_INCLUDED) { return LEVEL_COMES_WITH_C1X; }
  if (downloaded) { return LEVEL_DOWNLOADED; }
  return LEVEL_OWN;
}

/* where each level is from, and its place among those that come with c1x, by
   level_src/included_levels.txt and each source's .online_level.json */
static void FindKinds(const char *repo, custom_levels *levels) {
  char path[PATH_MAX_LEN];
  char *included;
  int i, rank;

  JoinPath(path, sizeof(path), repo, INCLUDED_LEVELS_FILE);
  included = ReadWholeFileOrEmpty(path);
  for (i = 0; i < levels->count; i++) {
    rank = IncludedRank(included, levels->names[i]);
    levels->included_ranks[i] = rank;
    levels->online_ids[i] = OnlineLevelIdOf(repo, levels->names[i]);
    levels->kinds[i] = KindOfLevel(rank, levels->online_ids[i] != 0);
  }
  SDL_free(included);
}

static void LevelToSort(const custom_levels *levels, int index, custom_level *level) {
  SDL_strlcpy(level->name, levels->names[index], sizeof(level->name));
  SDL_strlcpy(level->title, levels->titles[index], sizeof(level->title));
  level->built = levels->built[index];
  level->has_source = levels->has_source[index];
  level->rank = levels->included_ranks[index];
  level->kind = levels->kinds[index];
  level->online_id = levels->online_ids[index];
}

static void PutSortedLevel(custom_levels *levels, int index, const custom_level *level) {
  SDL_strlcpy(levels->names[index], level->name, sizeof(levels->names[0]));
  SDL_strlcpy(levels->titles[index], level->title, sizeof(levels->titles[0]));
  levels->built[index] = level->built;
  levels->has_source[index] = level->has_source;
  levels->included_ranks[index] = level->rank;
  levels->kinds[index] = level->kind;
  levels->online_ids[index] = level->online_id;
}

static void SortLevels(custom_levels *levels) {
  static custom_level sorted[CUSTOM_LEVELS_MAX];
  int i;

  for (i = 0; i < levels->count; i++) { LevelToSort(levels, i, &sorted[i]); }
  SDL_qsort(sorted, levels->count, sizeof(sorted[0]), CompareLevels);
  for (i = 0; i < levels->count; i++) { PutSortedLevel(levels, i, &sorted[i]); }
}

/* when the file at path was last saved; 0 if it isn't a file */
static time_t SavedTime(const char *path) {
  struct stat info;

  if (stat(path, &info) != 0 || !S_ISREG(info.st_mode)) { return 0; }
  return info.st_mtime;
}

/* whether the builder reads file_name: blender's own files it doesn't, only the map exported from them */
static int IsBuildInput(const char *file_name) {
  return !HasExtension(file_name, ".blend") && !HasExtension(file_name, ".blend1");
}

/* when a file in folder that the builder reads was last saved; 0 if none */
static time_t NewestInputTime(const char *folder) {
  DIR *dir = opendir(folder);
  struct dirent *entry;
  char path[PATH_MAX_LEN];
  time_t newest = 0, saved;

  if (!dir) { return 0; }
  while ((entry = readdir(dir))) {
    if (!IsBuildInput(entry->d_name)) { continue; }
    JoinPath(path, sizeof(path), folder, entry->d_name);
    saved = SavedTime(path);
    if (saved > newest) { newest = saved; }
  }
  closedir(dir);
  return newest;
}

/* whether a source of the built level called name was saved after it was built */
static int IsOutOfDate(const char *repo, const char *name) {
  char path[PATH_MAX_LEN];
  time_t built;

  BuiltLevelPath(repo, name, ".nsd", path, sizeof(path));
  built = SavedTime(path);
  LevelSourcePath(repo, name, "", path, sizeof(path));
  return NewestInputTime(path) > built;
}

static void MarkOutOfDateLevels(const char *repo, custom_levels *levels) {
  int i;

  for (i = 0; i < levels->count; i++) {
    levels->out_of_date[i] = levels->built[i] && IsOutOfDate(repo, levels->names[i]);
  }
}

/* the text of the level called name's level.cfg (to SDL_free), "" if it has none */
static char *ReadLevelCfg(const char *repo, const char *name) {
  char path[PATH_MAX_LEN];

  LevelSourcePath(repo, name, "level.cfg", path, sizeof(path));
  return ReadWholeFileOrEmpty(path);
}

/* the title of the level called name, by its source's level.cfg if it has one */
static void ReadLevelTitle(const char *repo, const char *name, char *title, size_t size) {
  char *cfg;

  cfg = ReadLevelCfg(repo, name);
  LevelTitle(name, cfg, title, size);
  SDL_free(cfg);
}

/* the version the level at index was made on, "" for a built level without a
   source or one that comes with c1x, which is always the version it came with */
static void ReadLevelVersion(const char *repo, custom_levels *levels, int index) {
  char *cfg;

  levels->versions[index][0] = 0;
  if (!levels->has_source[index]) { return; }
  if (levels->kinds[index] == LEVEL_COMES_WITH_C1X) { return; }
  cfg = ReadLevelCfg(repo, levels->names[index]);
  LevelVersionLabel(cfg, levels->versions[index], sizeof(levels->versions[index]));
  SDL_free(cfg);
}

static void FindVersions(const char *repo, custom_levels *levels) {
  int i;

  for (i = 0; i < levels->count; i++) { ReadLevelVersion(repo, levels, i); }
}

static void FindTitles(const char *repo, custom_levels *levels) {
  int i;

  for (i = 0; i < levels->count; i++) {
    ReadLevelTitle(repo, levels->names[i], levels->titles[i], sizeof(levels->titles[i]));
  }
}

void ListCustomLevels(const char *repo, custom_levels *levels) {
  char folder[PATH_MAX_LEN];

  levels->count = 0;
  JoinPath(folder, sizeof(folder), repo, "build/levels");
  AddBuiltLevels(folder, levels);
  JoinPath(folder, sizeof(folder), repo, "level_src");
  AddLevelSources(folder, levels);
  FindTitles(repo, levels);
  FindKinds(repo, levels);
  SortLevels(levels);
  MarkOutOfDateLevels(repo, levels);
  FindVersions(repo, levels);
}

/* the index of the level called name, or -1 if there's none */
int FindCustomLevel(const custom_levels *levels, const char *name) {
  int i;

  for (i=0;i<levels->count;i++) {
    if (SDL_strcmp(levels->names[i], name) == 0) { return i; }
  }
  return -1;
}

const char *CustomLevelStatus(const custom_levels *levels, int index) {
  if (!levels->built[index]) { return "not built"; }
  if (levels->out_of_date[index]) { return "out of date"; }
  return "built";
}

const char *BuildButtonLabel(const custom_levels *levels, int index) {
  return levels->built[index] ? "Rebuild" : "Build";
}

int NeedsBuildBeforePlay(const custom_levels *levels, int index) {
  return !levels->built[index] || levels->out_of_date[index];
}

/* <name>.<anything>: its .nsd and .nsf, and the song and .volume a build copies beside them */
static int IsBuiltFileOf(const char *file, const char *name) {
  size_t len = SDL_strlen(name);

  return SDL_strncmp(file, name, len) == 0 && file[len] == '.';
}

static int RemoveBuiltFiles(const char *repo, const char *name) {
  char folder[PATH_MAX_LEN], path[PATH_MAX_LEN];
  struct dirent *entry;
  DIR *dir;
  int removed = 1;

  JoinPath(folder, sizeof(folder), repo, "build/levels");
  dir = opendir(folder);
  if (!dir) { return 1; }
  while ((entry = readdir(dir))) {
    if (!IsBuiltFileOf(entry->d_name, name)) { continue; }
    JoinPath(path, sizeof(path), folder, entry->d_name);
    removed = RemoveFileTree(path) && removed; /* in this order, so it tries every file */
  }
  closedir(dir);
  return removed;
}

/* only a name boot_level takes, so never one reaching out of level_src/. the build
   stays until the source is gone, so a level that's half deleted is still listed */
int DeleteCustomLevel(const char *repo, const char *name) {
  char path[PATH_MAX_LEN];

  if (!IsBootableName(name)) { return 0; }
  LevelSourcePath(repo, name, "", path, sizeof(path));
  return RemoveFileTree(path) && RemoveBuiltFiles(repo, name);
}

/* capitals aside, as titles that differ only in those look alike in a list */
int SharesTitle(const custom_levels *levels, int index) {
  int i;

  for (i = 0; i < levels->count; i++) {
    if (i != index && SDL_strcasecmp(levels->titles[i], levels->titles[index]) == 0) { return 1; }
  }
  return 0;
}

void CustomLevelLabel(const custom_levels *levels, int index, char *label, size_t size) {
  if (levels->built[index]) {
    SDL_strlcpy(label, levels->titles[index], size);
  } else {
    SDL_snprintf(label, size, "%s (not built)", levels->titles[index]);
  }
}

void LevelSourcesFolderUrl(const char *repo, char *url, size_t size) {
  char path[PATH_MAX_LEN];

  JoinPath(path, sizeof(path), repo, "level_src");
  FileUrl(path, url, size);
}
