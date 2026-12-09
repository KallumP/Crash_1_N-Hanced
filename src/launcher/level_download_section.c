/*
 * downloading a level shared online into level_src/ and building it
 * (c1x_tools download-level, in the background)
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "level_download_section.h"
#include "command.h"
#include "online_levels.h"
#include "paths.h"
#include "ui.h"

#define DOWNLOAD_COMMAND_MAX (PATH_MAX_LEN + 64)

static background_command level_download;
static char download_name[ONLINE_LEVEL_TEXT_MAX];
static int download_id;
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

  has_command = DownloadLevelCommand(repo, id, command, sizeof(command));
  if (!StartToolsCommand(&level_download, repo, has_command, command, problem,
    sizeof(problem))) { return; }
  SDL_strlcpy(download_name, name, sizeof(download_name));
  download_id = id;
}

void ForgetLevelDownload(int id) {
  if (id == 0 || id != download_id || IsLevelDownloading()) { return; }
  level_download.output[0] = 0;
  problem[0] = 0;
}

int UpdateLevelDownload(void) {
  return UpdateBackgroundCommand(&level_download);
}

void StopLevelDownload(void) {
  StopBackgroundCommand(&level_download);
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

void DrawLevelDownloadStatus(void) {
  if (problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", problem); }
  if (!level_download.output[0] || IsLevelDownloading()) { return; }
  if (DidBackgroundCommandFail(&level_download)) {
    DrawDownloadProblem();
    DrawCommandOutput("download_output", &level_download);
  } else {
    igText("Downloaded and built %s.", download_name);
  }
}
