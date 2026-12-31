/*
 * extracting a game's files from a disc image, from the launcher's game section or a player's customization: a row of
 * Browse, a disc image field and Extract, saying how it went under it, each game's its own
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "extract_section.h"
#include "extraction.h"
#include "file_dialog.h"
#include "paths.h"
#include "ui.h"

#define GAMES 3
#define EXTRACT_BUTTON_WIDTH 120.0f

static const char image_hint[] = "Disc image (.bin or .iso)";

typedef struct {
  char image[PATH_MAX_LEN];
  extraction job;
  char problem[PATH_MAX_LEN + 64]; /* why the extraction couldn't start, or "" */
} extractor;

static extractor extractors[GAMES];

static void StartExtractingImage(extractor *e, const char *repo, int game) {
  char streams[PATH_MAX_LEN];

  e->problem[0] = 0;
  if (!e->image[0]) {
    SDL_strlcpy(e->problem, "Choose a disc image first.", sizeof(e->problem));
    return;
  }
  JoinPath(streams, sizeof(streams), repo, "streams");
  if (!StartExtraction(&e->job, e->image, streams, game)) {
    SDL_strlcpy(e->problem, "Couldn't start extracting.", sizeof(e->problem));
  }
}

static void DrawBrowseButton(extractor *e) {
  if (!CanChooseFiles()) { return; }
  if (igButton("Browse...", (ImVec2){0, 0})) {
    ChooseDiscImage(e->image, sizeof(e->image));
  }
  igSameLine(0, -1);
}

/* as wide as leaves room for Extract after it */
static void DrawImageField(extractor *e) {
  igSetNextItemWidth(-(EXTRACT_BUTTON_WIDTH + igGetStyle()->ItemSpacing.x));
  igInputTextWithHint("##disc_image", image_hint, e->image, sizeof(e->image), 0, 0, 0);
}

static void DrawExtractButton(extractor *e, const char *repo, int game) {
  int running = IsExtractionRunning(&e->job);
  const char *label = "Extract";

  if (running) { label = "Extracting..."; }
  igBeginDisabled(running);
  if (igButton(label, (ImVec2){EXTRACT_BUTTON_WIDTH, 0})) { StartExtractingImage(e, repo, game); }
  igEndDisabled();
}

static void DrawExtractionResult(const extractor *e) {
  if (e->problem[0]) {
    igTextColored(PROBLEM_COLOUR, "%s", e->problem);
  } else if (!IsExtractionRunning(&e->job) && e->job.message[0]) {
    if (e->job.file_count < 0) {
      igTextColored(PROBLEM_COLOUR, "%s", e->job.message);
    } else {
      igTextWrapped("%s", e->job.message);
    }
  }
}

/* what to do when game's (1, 2 or 3) files are missing */
void DrawChooseDiscImage(int game) {
  if (game == 1) {
    igTextWrapped("Choose a disc image (.bin or .iso) from your own copy of Crash Bandicoot's USA version below and "
      "extract them.");
  } else {
    igTextWrapped("Choose a disc image (.bin or .iso) from your own copy of Crash %d's USA version below and extract "
      "them.", game);
  }
}

/* game's (1, 2 or 3); returns 1 when an extraction has just finished, so the files can be checked again */
int DrawExtractStreams(const char *repo, int game) {
  extractor *e;
  int finished;

  if (game < 1 || game > GAMES) { return 0; }
  e = &extractors[game - 1];
  igPushID_Int(game);
  DrawBrowseButton(e);
  DrawImageField(e);
  igSameLine(0, -1);
  DrawExtractButton(e, repo, game);
  finished = UpdateExtraction(&e->job);
  DrawExtractionResult(e);
  igPopID();
  return finished && e->job.file_count > 0;
}

void DrawStreamsExtracted(int game) {
  const extraction *job;

  if (game < 1 || game > GAMES) { return; }
  job = &extractors[game - 1].job;
  if (!IsExtractionRunning(job) && job->file_count > 0) { igTextWrapped("%s", job->message); }
}

int IsStreamsExtractionUnfinished(int game) {
  return game >= 1 && game <= GAMES && IsExtractionUnfinished(&extractors[game - 1].job);
}
