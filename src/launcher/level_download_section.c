/*
 * downloading a level shared on mod.io into level_src/ and building it
 * (c1x_tools download-level, in the background), with the sign-in to mod.io a
 * download may need, after which it's downloaded again
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "level_download_section.h"
#include "command.h"
#include "online_levels.h"
#include "paths.h"
#include "sign_in.h"
#include "sign_in_section.h"
#include "ui.h"

#define DOWNLOAD_COMMAND_MAX (PATH_MAX_LEN + 64)

static background_command level_download;
static int download_id; /* the last download's level's mod's id */
static char download_name[ONLINE_LEVEL_TEXT_MAX];
static char problem[DOWNLOAD_COMMAND_MAX + 32]; /* why it couldn't start, or "" */

int IsLevelDownloading(void) {
  return IsBackgroundCommandRunning(&level_download);
}

/* whether the download of the level with mod id started */
static int StartDownloadOf(const char *repo, int id) {
  char command[DOWNLOAD_COMMAND_MAX];
  int has_command;

  has_command = DownloadLevelCommand(repo, id, command, sizeof(command));
  return StartToolsCommand(&level_download, repo, has_command, command, problem,
    sizeof(problem));
}

void StartLevelDownload(const char *repo, int id, const char *name) {
  if (!StartDownloadOf(repo, id)) { return; }
  download_id = id;
  SDL_strlcpy(download_name, name, sizeof(download_name));
}

/* the last download again, as the player has signed in */
static void RetryLevelDownload(const char *repo) {
  StartDownloadOf(repo, download_id);
}

int UpdateLevelDownload(const char *repo) {
  int has_finished;

  has_finished = UpdateBackgroundCommand(&level_download);
  UpdateSignInSection();
  if (HasJustSignedIn()) { RetryLevelDownload(repo); }
  return has_finished;
}

void StopLevelDownload(void) {
  StopBackgroundCommand(&level_download);
  StopSignInSection();
}

static int DidDownloadWork(void) {
  return !IsLevelDownloading() && level_download.exit_code == 0;
}

static int DidDownloadNeedSignIn(void) {
  return !IsLevelDownloading() && DownloadNeedsSignIn(level_download.output);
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

void DrawLevelDownloadStatus(const char *repo) {
  if (problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", problem); }
  if (!level_download.output[0]) { return; }
  if (DidDownloadWork()) {
    igText("Downloaded and built %s.", download_name);
    return;
  }
  if (DidDownloadNeedSignIn()) {
    DrawSignInSection(repo);
    return;
  }
  if (IsLevelDownloading()) {
    igText("Downloading %s...", download_name);
  } else {
    DrawDownloadProblem();
  }
  DrawCommandOutput("download_output", &level_download);
}
