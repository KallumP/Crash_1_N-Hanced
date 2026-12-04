/*
 * the levels tab's levels shared on mod.io: the most downloaded, listed by c1x's
 * tools when the tab first opens, or those with the search box's name in theirs
 * when asked, each with a Download button that downloads it into level_src/
 * and builds it; and the downloaded levels with a newer file there, checked when
 * the tab first opens and after each download (c1x_tools list-online-levels,
 * download-level and check-level-updates, in the background)
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "online_levels_section.h"
#include "command.h"
#include "levels_section.h"
#include "level_updates.h"
#include "online_levels.h"
#include "paths.h"
#include "settings_section.h"
#include "sign_in.h"
#include "sign_in_section.h"
#include "tools.h"
#include "ui.h"

#define AUTHOR_WIDTH 140.0f
#define SEARCH_WIDTH 200.0f
#define COMMAND_MAX (PATH_MAX_LEN + 64)

static background_command level_list;     /* c1x_tools list-online-levels */
static background_command level_download; /* c1x_tools download-level */
static background_command update_check;   /* c1x_tools check-level-updates */
static level_updates updates;
static online_levels found;
static char search[ONLINE_SEARCH_MAX];   /* what's typed in the search box */
static char searched[ONLINE_SEARCH_MAX]; /* the search the list was for */
static int has_listed_top_levels;
static int download_id; /* the last download's level's mod's id */
static int has_checked_updates;
static char download_name[ONLINE_LEVEL_TEXT_MAX];
static char problem[COMMAND_MAX + 32]; /* why a list or download couldn't start, or "" */

int IsLevelDownloading(void) {
  return IsBackgroundCommandRunning(&level_download);
}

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

/* whether the download of the level with mod id started */
static int StartDownloadOf(const char *repo, int id) {
  char command[COMMAND_MAX];
  int has_command;

  has_command = DownloadLevelCommand(repo, id, command, sizeof(command));
  return StartToolsCommand(&level_download, repo, has_command, command, problem,
    sizeof(problem));
}

static void StartLevelDownload(const char *repo, int id, const char *name) {
  if (!StartDownloadOf(repo, id)) { return; }
  download_id = id;
  SDL_strlcpy(download_name, name, sizeof(download_name));
}

/* the last download again, as the player has signed in */
static void RetryLevelDownload(const char *repo) {
  StartDownloadOf(repo, download_id);
}

void StartLevelUpdate(const char *repo, int id, const char *title) {
  StartLevelDownload(repo, id, title);
}

/* a check that can't start, or can't reach mod.io, flags no level */
static void StartUpdateCheck(const char *repo) {
  char command[COMMAND_MAX], unsaid[COMMAND_MAX + 32];
  int has_command;

  updates.count = 0;
  has_command = CheckLevelUpdatesCommand(repo, command, sizeof(command));
  StartToolsCommand(&update_check, repo, has_command, command, unsaid, sizeof(unsaid));
}

int LevelUpdateIdOf(const char *name) {
  return UpdatableModId(&updates, name);
}

/* the levels the list has found so far; once a download finishes, the level
   it made is listed with the others, and for boot_level, and the levels with
   an update are checked again */
void UpdateOnlineLevelsSection(const char *repo) {
  int was_listing;

  was_listing = IsBackgroundCommandRunning(&level_list);
  UpdateBackgroundCommand(&level_list);
  if (was_listing) {
    FindOnlineLevels(level_list.output, &found);
  }
  if (UpdateBackgroundCommand(&update_check)) {
    FindLevelUpdates(update_check.output, &updates);
  }
  if (UpdateBackgroundCommand(&level_download)) {
    LoadLevelsSection(repo);
    ListSettingsLevels(repo);
    StartUpdateCheck(repo);
  }
  UpdateSignInSection();
  if (HasJustSignedIn()) { RetryLevelDownload(repo); }
}

void StopOnlineLevelsSection(void) {
  StopBackgroundCommand(&level_list);
  StopBackgroundCommand(&level_download);
  StopSignInSection();
  StopBackgroundCommand(&update_check);
}

int CanDownloadLevels(const char *repo) {
  return !IsListingOrDownloading() && CanBuildLevels(repo);
}

static void DrawOnlineLevelRow(const char *repo, int index, int can_download) {
  igTableNextRow(0, 0);
  igTableNextColumn();
  igAlignTextToFramePadding();
  igText("%s", found.names[index]);
  igTableNextColumn();
  igTextDisabled("by %s", found.authors[index]);
  igTableNextColumn();
  igPushID_Int(index);
  igBeginDisabled(!can_download);
  if (igButton("Download", (ImVec2){BUTTON_WIDTH, 0})) {
    StartLevelDownload(repo, found.ids[index], found.names[index]);
  }
  igEndDisabled();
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
  DrawFieldGroupTitle(title);
}

static void DrawOnlineLevelTable(const char *repo) {
  ImGuiTableFlags flags;
  int can_download, i;

  can_download = CanDownloadLevels(repo);
  flags = ImGuiTableFlags_SizingFixedFit;
  if (!igBeginTable("online_levels", 3, flags, (ImVec2){0, 0}, 0)) { return; }
  igTableSetupColumn("name", ImGuiTableColumnFlags_WidthStretch, 0, 0);
  igTableSetupColumn("author", ImGuiTableColumnFlags_WidthFixed, AUTHOR_WIDTH, 0);
  igTableSetupColumn("download", ImGuiTableColumnFlags_WidthFixed, BUTTON_WIDTH, 0);
  if (found.count > 0) { DrawListedLevelsTitle(); }
  for (i = 0; i < found.count; i++) { DrawOnlineLevelRow(repo, i, can_download); }
  igEndTable();
}

/* how the list went, in a line, with its output if it failed */
static void DrawLevelListStatus(void) {
  if (IsBackgroundCommandRunning(&level_list)) {
    igText("Looking for levels...");
  } else if (level_list.output[0] && level_list.exit_code != 0) {
    igTextColored(PROBLEM_COLOUR, "Couldn't look for levels:");
    DrawCommandOutput("list_output", &level_list);
  } else if (level_list.output[0] && found.count == 0 && searched[0]) {
    igText("No levels match \"%s\".", searched);
  } else if (level_list.output[0] && found.count == 0) {
    igText("No levels are online yet.");
  }
}

static int DidDownloadWork(void) {
  return !IsBackgroundCommandRunning(&level_download) && level_download.exit_code == 0;
}

static int DidDownloadNeedSignIn(void) {
  return !IsBackgroundCommandRunning(&level_download)
    && DownloadNeedsSignIn(level_download.output);
}

/* why the last download failed: before or after its level downloaded */
static void DrawDownloadProblem(void) {
  if (DidLevelDownload(level_download.output)) {
    igTextColored(PROBLEM_COLOUR, "%s downloaded, but didn't build; the output says why.",
      download_name);
  } else {
    igTextColored(PROBLEM_COLOUR, "%s didn't download; the output says why.",
      download_name);
  }
}

/* how the last download went: that it worked, the sign-in it needs, or a line
   saying it's running or why it failed, with its output */
static void DrawLevelDownloadStatus(const char *repo) {
  if (!level_download.output[0]) { return; }
  if (DidDownloadWork()) {
    igText("Downloaded and built %s: it's in the list above.", download_name);
    return;
  }
  if (DidDownloadNeedSignIn()) {
    DrawSignInSection(repo);
    return;
  }
  if (IsBackgroundCommandRunning(&level_download)) {
    igText("Downloading %s...", download_name);
  } else {
    DrawDownloadProblem();
  }
  DrawCommandOutput("download_output", &level_download);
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

static void CheckUpdatesOnce(const char *repo) {
  if (has_checked_updates || !AreToolsBuilt(repo)) { return; }
  has_checked_updates = 1;
  StartUpdateCheck(repo);
}

void DrawOnlineLevelsSection(const char *repo) {
  ListTopLevelsOnce(repo);
  CheckUpdatesOnce(repo);
  DrawHeading("Online levels");
  igTextWrapped("Levels other players have shared. "
    "Browse the top levels or search for one below.");
  DrawSearch(repo);
  if (problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", problem); }
  DrawLevelListStatus();
  DrawOnlineLevelTable(repo);
  DrawLevelDownloadStatus(repo);
}
