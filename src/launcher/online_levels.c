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

/* the id at the start of a level's line, then the tab after it; 0 if there isn't one */
static int ReadIdAndTab(const char *line, size_t *length) {
  size_t digits;
  int id;

  id = ReadId(line, &digits);
  if (!id || line[digits] != '\t') { return 0; }
  *length = digits + 1;
  return id;
}

/* the field after field (length long), past the tab between them; 0 if there's no tab */
static const char *FieldAfter(const char *field, size_t length) {
  if (field[length] != '\t') { return 0; }
  return field + length + 1;
}

/* more could be too big for an int */
#define DOWNLOADS_DIGITS_MAX 9

static int IsDownloadCount(const char *field, size_t length) {
  return length > 0 && length <= DOWNLOADS_DIGITS_MAX && DigitCount(field) == length;
}

/* a level's line, after its prefix, as the next of levels; a line that isn't
   one is skipped */
static void ReadLevelLine(const char *line, online_levels *levels) {
  size_t id_length, author_length, name_length, downloads_length;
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
  CopyCutShort(levels->updated[at], ONLINE_LEVEL_DAY_MAX, updated, LineLength(updated));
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

int DidLevelDownload(const char *output) {
  return SDL_strncmp(output, DOWNLOADED, SDL_strlen(DOWNLOADED)) == 0
    || SDL_strstr(output, "\n" DOWNLOADED) != 0;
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

static const char *const MONTHS[] = {
  "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};

/* 1st, 2nd, 3rd, 21st...; 11th to 13th, like the rest, end th */
static const char *OrdinalEnding(int day_of_month) {
  if (day_of_month / 10 == 1) { return "th"; }
  switch (day_of_month % 10) {
  case 1: return "st";
  case 2: return "nd";
  case 3: return "rd";
  default: return "th";
  }
}

/* the number of digits digits long at text; -1 if they aren't all digits */
static int ReadNumber(const char *text, size_t digits) {
  if (DigitCount(text) < digits) { return -1; }
  return SDL_atoi(text);
}

/* whether day is YYYY-MM-DD, with a month and day of the month there can be */
static int IsDay(const char *day, int year, int month, int day_of_month) {
  return year >= 0 && month >= 1 && month <= 12 && day_of_month >= 1
    && day_of_month <= 31 && day[4] == '-' && day[7] == '-';
}

void ReadableDay(const char *day, char *text, size_t size) {
  int year, month, day_of_month;

  if (SDL_strlen(day) != SDL_strlen("YYYY-MM-DD")) {
    SDL_strlcpy(text, day, size);
    return;
  }
  year = ReadNumber(day, 4);
  month = ReadNumber(day + 5, 2);
  day_of_month = ReadNumber(day + 8, 2);
  if (!IsDay(day, year, month, day_of_month)) {
    SDL_strlcpy(text, day, size);
    return;
  }
  SDL_snprintf(text, size, "%d%s %s, %d", day_of_month, OrdinalEnding(day_of_month),
    MONTHS[month - 1], year);
}
