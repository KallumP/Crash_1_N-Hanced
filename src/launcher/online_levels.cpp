/*
 * listing the levels shared online, and downloading one, with c1x's tools
 * (c1x_tools list-online-levels and download-level)
 */
#include <SDL2/SDL.h>
#include "online_levels.h"
#include "level_build.h"
#include "tool_output.h"
#include "tools.h"

#define DOWNLOAD_ARGS_MAX 48
#define LIST_COMMAND "list-online-levels"
/* what the tools say before each level's line. onlineLevels.ts has the same
   text, and one of its tests checks the two are the same */
#define ONLINE_LEVEL "online level: "
/* what the tools say at the start of a line once a level is downloaded, before it's
   built. levelDownload.ts has the same text, and one of its tests checks the two
   are the same */
#define DOWNLOADED "downloaded "
/* what the tools say before the folder it went into. levelDownload.ts has the same
   text, and one of its tests checks the two are the same */
#define DOWNLOADED_INTO " into level_src/"

int IsSearchCharacter(int c) {
  return IsAsciiAlnum(c) || c == ' ' || c == '-' || c == '_';
}

void TidySearch(const char *search, char *tidy, size_t size) {
  size_t length;
  const char *c;

  length = 0;
  for (c = search; *c && length + 1 < size; c++) {
    if (*c == ' ' && (length == 0 || tidy[length - 1] == ' ')) { continue; }
    tidy[length++] = *c;
  }
  if (length > 0 && tidy[length - 1] == ' ') { length--; }
  tidy[length] = 0;
}


int ListOnlineLevelsCommand(const char *repo, const char *name, char *command,
  size_t size) {
  char args[sizeof(LIST_COMMAND) + ONLINE_SEARCH_MAX];

  if (!IsToolsArgument(name, ONLINE_SEARCH_MAX, IsSearchCharacter)) { return 0; }
  if (!name[0]) { return ToolsCommand(repo, LIST_COMMAND, command, size); }
  SDL_snprintf(args, sizeof(args), LIST_COMMAND " %s", name);
  return ToolsCommand(repo, args, command, size);
}

int DownloadLevelCommand(const char *repo, int id, char *command, size_t size) {
  char args[DOWNLOAD_ARGS_MAX];

  SDL_snprintf(args, sizeof(args), "download-level %d", id);
  return ToolsCommand(repo, args, command, size);
}

/* more could be too big for an int */
#define DOWNLOADS_DIGITS_MAX 9

static int IsDownloadCount(const char *field, size_t length) {
  return length > 0 && length <= DOWNLOADS_DIGITS_MAX && DigitCount(field) == length;
}

/* the folder after a level line's c1x version, if the level's yours, or "" if it's too long */
static void ReadOwnFolder(const char *version, size_t version_length, char *folder) {
  const char *field;

  folder[0] = 0;
  field = FieldAfter(version, version_length);
  if (field) { CopyWhole(folder, SETTINGS_BOOT_LEVEL_MAX + 1, field, FieldLength(field)); }
}

/* the c1x version after a level line's update day, then the folder after that */
static void ReadVersionAndFolder(const char *updated, size_t updated_length,
  online_levels *levels, int at) {
  const char *version;
  size_t version_length;

  version = FieldAfter(updated, updated_length);
  if (!version) { version = ""; }
  version_length = FieldLength(version);
  LevelVersionTextLabel(version, version_length, levels->version_labels[at],
    LEVEL_VERSION_LABEL_MAX);
  ReadOwnFolder(version, version_length, levels->your_folders[at]);
}

/* a level's line, after its prefix, as the next of levels; a line that isn't
   one is skipped */
static void ReadLevelLine(const char *line, online_levels *levels) {
  size_t id_length, author_length, name_length, downloads_length, updated_length;
  const char *author, *name, *downloads, *updated;
  int id, at;

  id = ReadIdAndTab(line, &id_length);
  if (!id) { return; }
  author = line + id_length;
  author_length = FieldLength(author);
  name = FieldAfter(author, author_length);
  if (!name) { return; }
  name_length = FieldLength(name);
  downloads = FieldAfter(name, name_length);
  if (!downloads) { return; }
  downloads_length = FieldLength(downloads);
  updated = FieldAfter(downloads, downloads_length);
  if (!updated || !IsDownloadCount(downloads, downloads_length)) { return; }
  at = levels->count;
  levels->ids[at] = id;
  CopyCutShort(levels->authors[at], ONLINE_LEVEL_TEXT_MAX, author, author_length);
  CopyCutShort(levels->names[at], ONLINE_LEVEL_TEXT_MAX, name, name_length);
  levels->downloads[at] = SDL_atoi(downloads);
  updated_length = FieldLength(updated);
  CopyCutShort(levels->updated[at], DAY_TEXT_MAX, updated, updated_length);
  ReadVersionAndFolder(updated, updated_length, levels, at);
  levels->count++;
}

void FindOnlineLevels(const char *output, online_levels *levels) {
  const char *line;
  size_t length;

  line = output;
  levels->count = 0;
  while (levels->count < ONLINE_LEVELS_MAX
    && (line = CompleteLineAfter(line, ONLINE_LEVEL, &length))) {
    ReadLevelLine(line, levels);
  }
}

/* the line saying the level downloaded, or 0 if there's none */
static const char *DownloadedLine(const char *output) {
  const char *line;

  if (SDL_strncmp(output, DOWNLOADED, SDL_strlen(DOWNLOADED)) == 0) { return output; }
  line = SDL_strstr(output, "\n" DOWNLOADED);
  return line ? line + 1 : 0;
}

int DidLevelDownload(const char *output) {
  return DownloadedLine(output) != 0;
}

/* the last, as the level's name before it could say the same */
static const char *LastIntoLevelSources(const char *line) {
  const char *at, *last;
  size_t length;

  length = LineLength(line);
  last = 0;
  for (at = line; (at = SDL_strstr(at, DOWNLOADED_INTO)) && at < line + length; at++) { last = at; }
  return last;
}

void DownloadedFolder(const char *output, char *folder, size_t size) {
  const char *line, *into;

  folder[0] = 0;
  line = DownloadedLine(output);
  if (!line) { return; }
  into = LastIntoLevelSources(line);
  if (!into) { return; }
  into += SDL_strlen(DOWNLOADED_INTO);
  CopyWhole(folder, size, into, LineLength(into));
}

void LevelDownloadFailure(const char *output, const char *name,
  int has_game_files, char *text, size_t size) {
  if (!DidLevelDownload(output)) {
    SDL_snprintf(text, size, "%s didn't download; the output says why.", name);
  } else if (!has_game_files) {
    SDL_snprintf(text, size, "%s downloaded, but " NEEDS_GAME_FILES, name);
  } else {
    SDL_snprintf(text, size, "%s downloaded, but didn't build; the output says why.",
      name);
  }
}

int IsDownloadOutputWorthShowing(const char *output, int has_game_files) {
  return has_game_files || !DidLevelDownload(output);
}
