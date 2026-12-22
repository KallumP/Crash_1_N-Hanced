/*
 * the levels tab's levels shared online: the most downloaded, listed by c1x's
 * tools when the Browse online levels tab first opens, or those with the search box's name in theirs
 * when asked (c1x_tools list-online-levels, in the background), each with a
 * Download button (level_download_section.h)
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "online_levels_section.h"
#include "command.h"
#include "level_download_section.h"
#include "levels_section.h"
#include "online_levels.h"
#include "days.h"
#include "paths.h"
#include "tools.h"
#include "ui.h"

#define AUTHOR_HEADER "Made by"
#define AUTHOR_WIDTH_MAX 140.0f
#define DOWNLOADS_HEADER "Downloads"
#define UPDATED_HEADER "Last updated"
#define ACTION_HEADER "Action"
#define SEARCH_WIDTH 200.0f
#define COMMAND_MAX (PATH_MAX_LEN + 64)
#define DOWNLOADING "Downloading..."

static background_command level_list;
static online_levels found;
static char search[ONLINE_SEARCH_MAX];   /* what's typed in the search box */
static char searched[ONLINE_SEARCH_MAX]; /* the search the list was for */
static int has_listed_top_levels;
static char problem[COMMAND_MAX + 32]; /* why a list couldn't start, or "" */

static int IsListingOrDownloading(void) {
  return IsBackgroundCommandRunning(&level_list) || IsLevelDownloading();
}

/* lists the levels with name in theirs, or the top levels for "" */
static void StartLevelList(const char *repo, const char *name) {
  char command[COMMAND_MAX], tidy[ONLINE_SEARCH_MAX];
  int has_command;

  TidySearch(name, tidy, sizeof(tidy));
  has_command = ListOnlineLevelsCommand(repo, tidy, command, sizeof(command));
  if (StartToolsCommand(&level_list, repo, has_command, command, problem,
    sizeof(problem))) {
    found.count = 0;
    SDL_strlcpy(searched, tidy, sizeof(searched));
  }
}

void UpdateOnlineLevelsSection(void) {
  int was_listing, finished;

  was_listing = IsBackgroundCommandRunning(&level_list);
  finished = UpdateBackgroundCommand(&level_list);
  if (was_listing || finished) {
    FindOnlineLevels(level_list.output, &found);
  }
}

void StopOnlineLevelsSection(void) {
  StopBackgroundCommand(&level_list);
}

typedef enum { CAN_DOWNLOAD, IS_DOWNLOADING, HAS_LATEST, HAS_UPDATE } download_state;

/* a level you uploaded that's still in your own levels counts as having it */
static download_state DownloadStateOf(int id, const char *your_folder) {
  if (IsDownloadingLevel(id)) { return IS_DOWNLOADING; }
  if (HasOnlineLevelUpdate(id)) { return HAS_UPDATE; }
  if (HasOnlineLevel(id) || HasOwnLevel(your_folder)) { return HAS_LATEST; }
  return CAN_DOWNLOAD;
}

static const char *DownloadButtonLabel(download_state state) {
  switch (state) {
  case IS_DOWNLOADING: return DOWNLOADING;
  case HAS_UPDATE: return "Update";
  default: return "Download";
  }
}

static void DrawDownloadTooltip(download_state state) {
  if (state == HAS_UPDATE) {
    DrawTooltip("You have this level, and its maker has uploaded it again: "
      "download and build the newer upload. "
      "Changes you've made to it are lost.");
  } else if (state == HAS_LATEST) {
    DrawTooltip("You have this level already: it's in the \"View local levels\" tab.");
  }
}

static download_state DownloadStateAt(int index) {
  return DownloadStateOf(found.ids[index], found.your_folders[index]);
}

/* as wide as the widest button showing, so the column only widens while one says it's downloading */
static float DownloadButtonWidth(void) {
  float widest;
  int i;

  widest = TextWidth(ACTION_HEADER);
  for (i = 0; i < found.count; i++) {
    widest = SDL_max(widest, ButtonWidth(DownloadButtonLabel(DownloadStateAt(i))));
  }
  return widest;
}

static int CanClickDownload(download_state state, int can_download) {
  if (!can_download || state == HAS_LATEST) { return 0; }
  return state != HAS_UPDATE || !IsCheckingLevelUpdates();
}

static void DrawDownloadButton(const char *repo, int index, int can_download) {
  int id;
  download_state state;

  id = found.ids[index];
  state = DownloadStateAt(index);
  igBeginDisabled(!CanClickDownload(state, can_download));
  if (igButton(DownloadButtonLabel(state), (ImVec2){DownloadButtonWidth(), 0})) {
    StartLevelDownload(repo, id, found.names[index]);
  }
  igEndDisabled();
  DrawDownloadTooltip(state);
}

typedef void (*cell_text_writer)(int index, char *text, size_t size);

static void WriteAuthor(int index, char *text, size_t size) {
  SDL_strlcpy(text, found.authors[index], size);
}

static void WriteDownloads(int index, char *text, size_t size) {
  SDL_snprintf(text, size, "%d", found.downloads[index]);
}

static void WriteUpdatedDay(int index, char *text, size_t size) {
  ReadableDay(found.updated[index], text, size);
}

static float WidestCellWidth(const char *header, cell_text_writer write_text) {
  char text[ONLINE_LEVEL_TEXT_MAX];
  float widest;
  int i;

  widest = TextWidth(header);
  for (i = 0; i < found.count; i++) {
    write_text(i, text, sizeof(text));
    widest = SDL_max(widest, TextWidth(text));
  }
  return widest;
}

static void DrawGreyedCell(int index, cell_text_writer write_text) {
  char text[ONLINE_LEVEL_TEXT_MAX];

  write_text(index, text, sizeof(text));
  DrawGreyedTextShownWholeOnHover(text);
}

static float VersionWidth(void) {
  return LevelVersionColumnWidth(found.version_labels, found.count);
}

static float AuthorWidth(void) {
  return SDL_min(AUTHOR_WIDTH_MAX, WidestCellWidth(AUTHOR_HEADER, WriteAuthor));
}

static void DrawOnlineLevelRow(const char *repo, int index, int can_download) {
  BeginLevelListRow();
  DrawTextShownWholeOnHover(found.names[index]);
  igTableNextColumn();
  DrawLevelVersionLabel(found.version_labels[index]);
  igTableNextColumn();
  DrawGreyedCell(index, WriteAuthor);
  igTableNextColumn();
  DrawGreyedCell(index, WriteDownloads);
  igTableNextColumn();
  DrawGreyedCell(index, WriteUpdatedDay);
  igTableNextColumn();
  igPushID_Int(index);
  DrawDownloadButton(repo, index, can_download);
  igPopID();
}

/* what the list is of, as the level list's groups are titled: the top levels, or
   those with the search in their name */
static void DrawListedLevelsTitle(void) {
  char title[ONLINE_SEARCH_MAX + 32];

  if (searched[0]) {
    SDL_snprintf(title, sizeof(title), "Levels with \"%s\" in their name", searched);
  } else {
    SDL_snprintf(title, sizeof(title), "Top %d most downloaded", TOP_LEVELS);
  }
  DrawLevelListGroup(title);
}

/* whether the last list worked, so its table shows, even with no levels in it */
static int HasListed(void) {
  return level_list.output[0] && !IsBackgroundCommandRunning(&level_list)
    && level_list.exit_code == 0;
}

static void DrawNoLevelsFound(void) {
  char note[ONLINE_SEARCH_MAX + 48];

  if (searched[0]) {
    SDL_snprintf(note, sizeof(note), "No levels have \"%s\" in their name.", searched);
  } else {
    SDL_strlcpy(note, "No levels are online yet.", sizeof(note));
  }
  DrawLevelListNote(note);
}

static float DownloadsWidth(void) {
  return WidestCellWidth(DOWNLOADS_HEADER, WriteDownloads);
}

static float UpdatedWidth(void) {
  return WidestCellWidth(UPDATED_HEADER, WriteUpdatedDay);
}

static const level_list_column ONLINE_TABLE_COLUMNS[] = {
  { "Level", ImGuiTableColumnFlags_WidthStretch, 0 },
  { LEVEL_VERSION_HEADER, ImGuiTableColumnFlags_WidthFixed, VersionWidth },
  { AUTHOR_HEADER, ImGuiTableColumnFlags_WidthFixed, AuthorWidth },
  { DOWNLOADS_HEADER, ImGuiTableColumnFlags_WidthFixed, DownloadsWidth },
  { UPDATED_HEADER, ImGuiTableColumnFlags_WidthFixed, UpdatedWidth },
  { ACTION_HEADER, ImGuiTableColumnFlags_WidthFixed, DownloadButtonWidth },
};

static void DrawOnlineLevelTable(const char *repo) {
  int can_download, i;

  if (found.count == 0 && !HasListed()) { return; }
  can_download = !IsListingOrDownloading() && CanBuildLevels(repo);
  if (!BeginLevelListWithColumns("online_levels", ONLINE_TABLE_COLUMNS,
    (int)SDL_arraysize(ONLINE_TABLE_COLUMNS))) { return; }
  DrawListedLevelsTitle();
  DrawStillHeaderRow();
  for (i = 0; i < found.count; i++) { DrawOnlineLevelRow(repo, i, can_download); }
  if (found.count == 0) { DrawNoLevelsFound(); }
  EndLevelList();
}

/* how the list went, in a line, with its output if it failed */
static void DrawLevelListStatus(void) {
  if (IsBackgroundCommandRunning(&level_list)) {
    igText("Looking for levels...");
  } else if (level_list.output[0] && level_list.exit_code != 0) {
    igTextColored(PROBLEM_COLOUR, "Couldn't look for levels:");
    DrawCommandOutput("list_output", &level_list);
  }
}

static const typed_field SEARCH_FIELD = {
  "##search", "Level name", "Leave it empty for the most downloaded levels.",
  SEARCH_WIDTH, IsSearchCharacter,
  "Find levels", "List the online levels with this in their name.", 0,
};

static void DrawSearch(const char *repo) {
  igBeginDisabled(IsListingOrDownloading() || !AreToolsBuilt(repo));
  if (DrawTypedField(&SEARCH_FIELD, search, sizeof(search))) {
    StartLevelList(repo, search);
  }
  igEndDisabled();
}

static void ListTopLevelsOnce(const char *repo) {
  if (has_listed_top_levels || !AreToolsBuilt(repo)) { return; }
  has_listed_top_levels = 1;
  StartLevelList(repo, "");
}

void DrawOnlineLevelsSection(const char *repo) {
  ListTopLevelsOnce(repo);
  igTextWrapped("Levels other players have shared. "
    "Browse the top levels or search for one below.");
  DrawSearch(repo);
  if (problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", problem); }
  DrawLevelListStatus();
  igSpacing();
  DrawOnlineLevelTable(repo);
}
