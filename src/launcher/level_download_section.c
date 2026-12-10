/*
 * downloading a level shared online into level_src/ and building it
 * (c1x_tools download-level, in the background)
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "level_download_section.h"
#include "levels_section.h"
#include "command.h"
#include "online_levels.h"
#include "paths.h"
#include "streams.h"
#include "ui.h"

#define DOWNLOAD_COMMAND_MAX (PATH_MAX_LEN + 64)
#define FAILURE_MAX (ONLINE_LEVEL_TEXT_MAX + 128)

static background_command level_download;
static char download_name[ONLINE_LEVEL_TEXT_MAX];
static int download_id;
static int can_build; /* whether the game's files were there to build it from */
static char problem[DOWNLOAD_COMMAND_MAX + 32]; /* why it couldn't start, or "" */

int IsLevelDownloading(void) {
  return IsBackgroundCommandRunning(&level_download);
}

int IsDownloadingLevel(int id) {
  return IsLevelDownloading() && download_id == id;
}

void StartLevelDownload(const char *repo, int id, const char *name) {
  char command[DOWNLOAD_COMMAND_MAX];
  int has_command;

  ForgetLevelBuildResult();
  has_command = DownloadLevelCommand(repo, id, command, sizeof(command));
  if (!StartToolsCommand(&level_download, repo, has_command, command, problem,
    sizeof(problem))) { return; }
  SDL_strlcpy(download_name, name, sizeof(download_name));
  download_id = id;
  can_build = CanLevelsBeBuilt(repo);
}

void ForgetLevelDownloadResult(void) {
  if (IsLevelDownloading()) { return; }
  level_download.output[0] = 0;
  problem[0] = 0;
}

void ForgetLevelDownload(int id) {
  if (id == 0 || id != download_id) { return; }
  ForgetLevelDownloadResult();
}

int UpdateLevelDownload(void) {
  return UpdateBackgroundCommand(&level_download);
}

void StopLevelDownload(void) {
  StopBackgroundCommand(&level_download);
}

/* a level that downloaded without the game's files to build it from has nothing
   in its output that the line over it doesn't say */
static int IsOutputWorthShowing(void) {
  return can_build || !DidLevelDownload(level_download.output);
}

static void DrawDownloadProblem(void) {
  char failure[FAILURE_MAX];

  LevelDownloadFailure(level_download.output, download_name, can_build, failure,
    sizeof(failure));
  igTextColored(PROBLEM_COLOUR, "%s", failure);
  if (IsOutputWorthShowing()) { DrawCommandOutput("download_output", &level_download); }
}

void DrawLevelDownloadStatus(void) {
  if (problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", problem); }
  if (!level_download.output[0] || IsLevelDownloading()) { return; }
  if (DidBackgroundCommandFail(&level_download)) {
    DrawDownloadProblem();
  } else {
    igText("Downloaded and built %s.", download_name);
  }
}
