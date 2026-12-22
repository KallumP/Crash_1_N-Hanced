/*
 * the launcher's levels tab, with a tab each for your levels and those online.
 * your levels lists every custom level, built or not; hovering one shows Play,
 * Build (build-level, in the background, so a level source dropped into level_src/
 * builds without node or the level editor) and, for a downloaded level or your own,
 * Delete. a downloaded level with a newer version online (c1x_tools
 * check-level-updates, run when the tab first opens) gets an Update button too
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "levels_section.h"
#include "level_build.h"
#include "level_download_section.h"
#include "level_delete_section.h"
#include "tools.h"
#include "levels.h"
#include "level_updates.h"
#include "help.h"
#include "online_levels_section.h"
#include "command.h"
#include "paths.h"
#include "settings_section.h"
#include "game_section.h"
#include "streams.h"
#include "ui.h"

#define STATUS_WIDTH 100.0f
#define VERSION_HEADER "Version"
#define OPTIONS_HEADER "Options"
#define ROW_BUTTON_MARGIN 12.0f
#define PLAY "Play"
#define REBUILD "Rebuild"
#define UPDATE "Update"
#define DELETE "Delete"
#define CHECK_AGAIN "Check again"
#define OPEN_LEVELS_FOLDER "Open levels folder"
#define BUILT_COLOUR       ((ImVec4){0.45f, 0.8f, 0.5f, 1.0f})
#define OUT_OF_DATE_COLOUR ((ImVec4){0.95f, 0.75f, 0.35f, 1.0f})
#define TITLE_SCREEN_DOT_COLOUR ((ImVec4){0.3f, 0.6f, 1.0f, 1.0f})
#define TITLE_SCREEN_ROW_COLOUR ((ImVec4){0.2f, 0.42f, 0.7f, 0.3f})
#define TITLE_SCREEN_TOOLTIP "Select \"CUSTOM LEVEL\" on the title screen to play this level. " \
  "To play a different level, click Play or Rebuild on it, " \
  "or choose it as Level on title screen in Settings."

static custom_levels levels;
static background_command build;
static background_command update_check;
static level_updates updates;
static int has_checked_updates;
static char last_built_level[SETTINGS_BOOT_LEVEL_MAX+1]; /* or the one building now */
static int play_after_build; /* whether the game starts once the build works */
static int had_game_files;
static char problem[PATH_MAX_LEN + 64];          /* why it couldn't start, or "" */
static char play_build_problem[PATH_MAX_LEN + 64];     /* why Play's build didn't start the game, or "" */

void LoadLevelsSection(const char *repo) {
  ListCustomLevels(repo, &levels);
}

void ForgetLevelBuildResult(void) {
  if (IsBackgroundCommandRunning(&build)) { return; }
  build.output[0] = 0;
  problem[0] = 0;
}

int StartLevelBuild(const char *repo, const char *level) {
  char command[PATH_MAX_LEN + 64];
  int has_command;

  ForgetLevelDownloadResult();
  SDL_strlcpy(last_built_level, level, sizeof(last_built_level));
  play_after_build = 0;
  had_game_files = IsBaseLevelThere(repo);
  has_command = BuildLevelCommand(repo, level, command, sizeof(command));
  return StartToolsCommand(&build, repo, has_command, command, problem, sizeof(problem));
}

/* a download builds its level too, so it counts */
int IsLevelBuilding(void) {
  return IsBackgroundCommandRunning(&build) || IsLevelDownloading();
}

int IsCheckingLevelUpdates(void) {
  return IsBackgroundCommandRunning(&update_check);
}

int HasOnlineLevel(int id) {
  return FindDownloadedLevel(&levels, id) >= 0;
}

int HasOnlineLevelUpdate(int id) {
  int index;

  index = FindDownloadedLevel(&levels, id);
  return index >= 0 && UpdatableLevelId(&updates, levels.names[index]) == id;
}

int HasOwnLevel(const char *folder) {
  return IsOwnLevel(&levels, folder);
}

int CanBuildLevels(const char *repo) {
  return AreToolsBuilt(repo) && !IsLevelBuilding();
}

/* a check that can't start, or can't reach the level server, leaves the levels as they were */
void CheckLevelUpdates(const char *repo) {
  char command[PATH_MAX_LEN + 64], ignored_problem[PATH_MAX_LEN + 96];
  int has_command;

  if (!AreToolsBuilt(repo)) { return; }
  has_command = CheckLevelUpdatesCommand(repo, command, sizeof(command));
  StartToolsCommand(&update_check, repo, has_command, command, ignored_problem,
    sizeof(ignored_problem));
}

static void FollowLevelUpdates(void) {
  if (UpdateBackgroundCommand(&update_check)) {
    ReadUpdateCheck(update_check.output, update_check.exit_code, &updates);
  }
}

/* once a download finishes, the level it made is listed here and for boot_level,
   and is checked for updates */
static void FollowLevelDownload(const char *repo) {
  if (!UpdateLevelDownload()) { return; }
  LoadLevelsSection(repo);
  ListSettingsLevels(repo);
  CheckLevelUpdates(repo);
}

static void FinishPlayAfterBuild(const char *repo) {
  if (build.exit_code == 0) {
    SaveAndStartGame(repo);
  } else {
    SDL_snprintf(play_build_problem, sizeof(play_build_problem),
      "%s didn't build, so the game wasn't started: the Levels tab says why.",
      last_built_level);
  }
  play_after_build = 0;
}

/* once a build finishes, the levels it made are listed here and for boot_level,
   a level that built goes on the title screen, and Play's build first ends here */
static void FollowLevelBuild(const char *repo) {
  if (!UpdateBackgroundCommand(&build)) { return; }
  LoadLevelsSection(repo);
  ListSettingsLevels(repo);
  if (build.exit_code == 0) { BootIntoLevel(repo, last_built_level); }
  if (play_after_build) { FinishPlayAfterBuild(repo); }
}

void UpdateLevelsSection(const char *repo) {
  FollowLevelUpdates();
  FollowLevelDownload(repo);
  FollowLevelBuild(repo);
}

/* whether the level called name is built first, as it isn't built or is out of date */
static int ShouldBuildBeforePlay(const char *repo, const char *name) {
  int index;

  index = FindCustomLevel(&levels, name);
  return index >= 0 && NeedsBuildBeforePlay(&levels, index) && AreToolsBuilt(repo);
}

/* the levels are listed again first, so one saved since they were listed counts as
   out of date; name is copied first, as it may be one of the list's own */
void PlayLevel(const char *repo, const char *name) {
  char level[SETTINGS_BOOT_LEVEL_MAX+1];

  SDL_strlcpy(level, name, sizeof(level));
  play_build_problem[0] = 0;
  LoadLevelsSection(repo);
  if (ShouldBuildBeforePlay(repo, level)) {
    play_after_build = StartLevelBuild(repo, level);
    if (!play_after_build) { SDL_strlcpy(play_build_problem, problem, sizeof(play_build_problem)); }
    return;
  }
  BootIntoLevel(repo, level);
  SaveAndStartGame(repo);
}

/* a level that needs building can't be played without the tools to build it */
int CanPlayLevel(const char *repo, const char *name) {
  int index;

  if (!CanStartGame(repo)) { return 0; }
  index = FindCustomLevel(&levels, name);
  return index < 0 || !NeedsBuildBeforePlay(&levels, index) || AreToolsBuilt(repo);
}

const char *PlayBuildProblem(void) {
  return play_build_problem;
}

int IsPlayingAfterBuild(void) {
  return play_after_build;
}

void StopLevelsSection(void) {
  StopBackgroundCommand(&update_check);
  StopLevelDownload();
}

static void DrawToolsMissing(const char *repo) {
  char path[PATH_MAX_LEN];

  ToolsPath(repo, path, sizeof(path));
  igTextColored(PROBLEM_COLOUR, "Levels can't be built: there's no %s.", path);
  igTextWrapped("Build it with make, which needs Node.js (see doc/building.md).");
}

static int IsBuildingLevelAt(int index) {
  return IsBackgroundCommandRunning(&build)
    && SDL_strcmp(last_built_level, levels.names[index]) == 0;
}

/* whether it's built, or what's being done to it */
static void DrawStatus(int index, int update_id) {
  const char *status;

  status = CustomLevelStatus(&levels, index);
  if (IsBuildingLevelAt(index)) {
    igText("building...");
  } else if (update_id && IsDownloadingLevel(update_id)) {
    igText("updating...");
  } else if (!levels.built[index]) {
    igTextDisabled("%s", status);
  } else {
    igTextColored(levels.out_of_date[index] ? OUT_OF_DATE_COLOUR : BUILT_COLOUR, "%s", status);
  }
}

/* a row's buttons are as wide as their labels, with room either side, so its name has room */
static float RowButtonWidth(const char *label) {
  return ButtonWidth(label) + 2 * ROW_BUTTON_MARGIN;
}

static float PlayWidth(void) { return RowButtonWidth(PLAY); }
static float BuildWidth(void) { return RowButtonWidth(REBUILD); }
static float UpdateWidth(void) { return RowButtonWidth(UPDATE); }
static float DeleteWidth(void) { return RowButtonWidth(DELETE); }

static void DrawPlayButton(const char *repo, int index) {
  int needs_build;

  needs_build = NeedsBuildBeforePlay(&levels, index);
  igBeginDisabled(!CanPlayLevel(repo, levels.names[index]));
  if (igButton(PLAY, (ImVec2){PlayWidth(), 0})) { PlayLevel(repo, levels.names[index]); }
  igEndDisabled();
  if (needs_build) {
    DrawTooltip("Build this level, put it on the title screen and start the game: "
      "choose CUSTOM LEVEL there to play it.");
  } else {
    DrawTooltip("Put this level on the title screen and start the game: choose "
      "CUSTOM LEVEL there to play it.");
  }
}

static void DrawBuildButton(const char *repo, int index, int can_build) {
  igBeginDisabled(!can_build);
  if (igButton(BuildButtonLabel(&levels, index), (ImVec2){BuildWidth(), 0})) {
    StartLevelBuild(repo, levels.names[index]);
  }
  igEndDisabled();
}

/* a level that comes with the game stays */
static int CanDelete(int index) {
  return levels.kinds[index] != LEVEL_COMES_WITH_C1X;
}

static void DrawDeleteButton(int index) {
  igBeginDisabled(IsLevelBuilding());
  if (DrawDangerButton(DELETE, DeleteWidth())) { AskToDeleteLevel(&levels, index); }
  igEndDisabled();
  DrawTooltip("Delete this level's folder and its build.");
}

/* while the check runs, its levels may be out of date: one just updated is still listed */
static void DrawUpdateButton(const char *repo, int index, int update_id) {
  igBeginDisabled(!CanBuildLevels(repo) || IsCheckingLevelUpdates());
  if (igButton(UPDATE, (ImVec2){UpdateWidth(), 0})) {
    StartLevelDownload(repo, update_id, levels.titles[index]);
  }
  igEndDisabled();
  DrawTooltip("Its maker has uploaded it again: download and build the newer upload. "
    "Changes you've made to this level are lost.");
}

static int IsOnTitleScreen(int index) {
  return SDL_strcmp(levels.names[index], TitleScreenLevel()) == 0;
}

static void DrawTitleScreenTooltip(int index) {
  if (IsOnTitleScreen(index)) { DrawTooltip(TITLE_SCREEN_TOOLTIP); }
}

static void DrawTitleScreenDot(void) {
  igSameLine(0, -1);
  DrawDot(TITLE_SCREEN_DOT_COLOUR, TITLE_SCREEN_TOOLTIP);
}

static void DrawLevelVersion(int index) {
  if (!levels.version_labels[index][0]) { return; }
  igTextDisabled("%s", levels.version_labels[index]);
  DrawTooltip("The version of Crash 1 N-Hanced the level editor last saved this level on.");
}

/* its title, with its folder's name after it when another level has the same
   title, and a dot after it if it's on the title screen */
static void DrawLevelName(int index) {
  igText("%s", levels.titles[index]);
  DrawTitleScreenTooltip(index);
  if (SharesTitle(&levels, index)) {
    igSameLine(0, -1);
    igTextDisabled("%s", levels.names[index]);
  }
  if (IsOnTitleScreen(index)) { DrawTitleScreenDot(); }
}

/* the level on the title screen is lit, so it stands out from the rest */
static void HighlightTitleScreenRow(int index) {
  if (!IsOnTitleScreen(index)) { return; }
  igTableSetBgColor(ImGuiTableBgTarget_RowBg0, igGetColorU32_Vec4(TITLE_SCREEN_ROW_COLOUR), -1);
}

/* Play, Rebuild and Delete show on the row under the mouse; Update always shows */
static void DrawLevelRow(const char *repo, int index, int can_build, int has_updates) {
  int update_id, is_hovered;

  update_id = UpdatableLevelId(&updates, levels.names[index]);
  is_hovered = BeginLevelListRow();
  HighlightTitleScreenRow(index);
  DrawLevelName(index);
  igTableNextColumn();
  DrawLevelVersion(index);
  igTableNextColumn();
  DrawStatus(index, update_id);
  igTableNextColumn();
  igPushID_Int(index);
  if (is_hovered) { DrawPlayButton(repo, index); }
  igTableNextColumn();
  if (is_hovered) { DrawBuildButton(repo, index, can_build); }
  igTableNextColumn();
  if (is_hovered && CanDelete(index)) { DrawDeleteButton(index); }
  if (has_updates) { igTableNextColumn(); }
  if (update_id) { DrawUpdateButton(repo, index, update_id); }
  igPopID();
}

static int HasAnyUpdate(void) {
  int i;

  for (i = 0; i < levels.count; i++) {
    if (UpdatableLevelId(&updates, levels.names[i])) { return 1; }
  }
  return 0;
}

static float TextWidth(const char *text) {
  ImVec2 size;

  igCalcTextSize(&size, text, 0, false, -1);
  return size.x;
}

static float VersionWidth(void) {
  float widest, width;
  int i;

  widest = TextWidth(VERSION_HEADER);
  for (i = 0; i < levels.count; i++) {
    width = TextWidth(levels.version_labels[i]);
    if (width > widest) { widest = width; }
  }
  return widest;
}

/* the first of the buttons' columns, so its header names them all */
static float OptionsWidth(void) {
  return SDL_max(PlayWidth(), TextWidth(OPTIONS_HEADER));
}

static float StatusWidth(void) { return STATUS_WIDTH; }
static float StretchedWidth(void) { return 0; }

typedef struct {
  const char *name; /* "##" names a column the header row leaves blank */
  ImGuiTableColumnFlags flags;
  float (*width)(void);
} level_table_column;

static const level_table_column LEVEL_TABLE_COLUMNS[] = {
  { "Level", ImGuiTableColumnFlags_WidthStretch, StretchedWidth },
  { VERSION_HEADER, ImGuiTableColumnFlags_WidthFixed, VersionWidth },
  { "Status", ImGuiTableColumnFlags_WidthFixed, StatusWidth },
  { OPTIONS_HEADER, ImGuiTableColumnFlags_WidthFixed, OptionsWidth },
  { "##build", ImGuiTableColumnFlags_WidthFixed, BuildWidth },
  { "##delete", ImGuiTableColumnFlags_WidthFixed, DeleteWidth },
};
/* only there when a level has an update */
static const level_table_column UPDATE_COLUMN = {
  "##update", ImGuiTableColumnFlags_WidthFixed, UpdateWidth
};

static int LevelTableColumnCount(int has_updates) {
  int count = (int)SDL_arraysize(LEVEL_TABLE_COLUMNS);

  if (has_updates) { return count + 1; }
  return count;
}

static void SetUpLevelTableColumn(const level_table_column *column) {
  igTableSetupColumn(column->name, column->flags, column->width(), 0);
}

/* the header row only names the columns, so it doesn't light up under the mouse */
static void DrawStillHeaderRow(void) {
  ImU32 header = igGetColorU32_Col(ImGuiCol_TableHeaderBg, 1.0f);

  igPushStyleColor_U32(ImGuiCol_HeaderHovered, header);
  igPushStyleColor_U32(ImGuiCol_HeaderActive, header);
  igTableHeadersRow();
  igPopStyleColor(2);
}

static void SetUpLevelTableColumns(int has_updates) {
  size_t i;

  for (i = 0; i < SDL_arraysize(LEVEL_TABLE_COLUMNS); i++) {
    SetUpLevelTableColumn(&LEVEL_TABLE_COLUMNS[i]);
  }
  if (has_updates) { SetUpLevelTableColumn(&UPDATE_COLUMN); }
  DrawStillHeaderRow();
}

static void DrawLevelTable(const char *repo, int can_build) {
  int has_updates, i;

  has_updates = HasAnyUpdate();
  if (!BeginLevelList("custom_levels", LevelTableColumnCount(has_updates))) { return; }
  SetUpLevelTableColumns(has_updates);
  for (i = 0; i < levels.count; i++) {
    if (StartsLevelKind(&levels, i)) {
      DrawLevelListGroup(LevelKindTitle(levels.kinds[i]));
    }
    DrawLevelRow(repo, i, can_build, has_updates);
  }
  if (levels.count == 0) {
    DrawLevelListNote("No levels yet: download one from Browse online levels, make one in the "
      "Level editor, or drop one into the levels folder.");
  }
  EndLevelList();
}

/* opens level_src/ in the file browser, to drop a downloaded level into */
static void DrawOpenLevelsFolderButton(const char *repo) {
  char url[FILE_URL_MAX];

  if (igButton(OPEN_LEVELS_FOLDER, (ImVec2){0, 0})) {
    LevelSourcesFolderUrl(repo, url, sizeof(url));
    SDL_OpenURL(url);
  }
  DrawTooltip("Each level is a folder in level_src/, with its map. Drop a level's "
    "folder in here to add it, then click Check again. Built levels go to build/levels/.");
}

/* how the last build went, or why it didn't start, in a line; while one is
   running, the level's row says so, so nothing does here */
static void DrawLevelBuildResult(void) {
  char failure[LEVEL_FAILURE_TEXT_MAX];

  if (IsBackgroundCommandRunning(&build)) { return; }
  if (problem[0]) {
    igTextColored(PROBLEM_COLOUR, "%s", problem);
  } else if (build.output[0] && build.exit_code != 0) {
    LevelBuildFailure(last_built_level, had_game_files, failure, sizeof(failure));
    igTextColored(PROBLEM_COLOUR, "%s", failure);
  } else if (build.output[0]) {
    igText("Built %s, and put it on the title screen.", last_built_level);
  }
}

void DrawLevelBuildStatus(void) {
  if (IsBackgroundCommandRunning(&build)) { igText("Building %s...", last_built_level); }
  DrawLevelBuildResult();
}

static void CheckUpdatesOnce(const char *repo) {
  if (has_checked_updates || !AreToolsBuilt(repo)) { return; }
  has_checked_updates = 1;
  CheckLevelUpdates(repo);
}

static void DrawCheckAgainButton(const char *repo) {
  if (igButton(CHECK_AGAIN, (ImVec2){0, 0})) {
    ForgetLevelDeleteProblem();
    LoadLevelsSection(repo);
    CheckLevelUpdates(repo);
  }
  DrawTooltip("Look for new level sources in level_src/, ones saved since they were built, "
    "and newer uploads of downloaded levels.");
}

/* how to use the list, with Check again and Open levels folder on its right */
static void DrawYourLevelsIntro(const char *repo) {
  float buttons;

  buttons = ButtonWidth(CHECK_AGAIN) + igGetStyle()->ItemSpacing.x + ButtonWidth(OPEN_LEVELS_FOLDER);
  if (!igBeginTable("your_levels_intro", 2, 0, (ImVec2){0, 0}, 0)) { return; }
  igTableSetupColumn("intro", ImGuiTableColumnFlags_WidthStretch, 0, 0);
  igTableSetupColumn("buttons", ImGuiTableColumnFlags_WidthFixed, buttons, 0);
  igTableNextRow(0, 0);
  igTableNextColumn();
  igAlignTextToFramePadding();
  igTextWrapped("Hover a level to play, rebuild or delete it.");
  igTableNextColumn();
  DrawCheckAgainButton(repo);
  igSameLine(0, -1);
  DrawOpenLevelsFolderButton(repo);
  igEndTable();
}

/* a build that failed with no game's files to build from only says that again */
static int IsBuildOutputWorthShowing(void) {
  return DidBackgroundCommandFail(&build) && had_game_files;
}

/* how the last build or download went, under whichever list is open */
static void DrawLevelResults(void) {
  DrawLevelBuildResult();
  if (IsBuildOutputWorthShowing()) { DrawCommandOutput("build_output", &build); }
  DrawLevelDownloadStatus();
}

/* so nothing under the lists says the deleted level was built or downloaded */
static void ForgetResultsOf(const char *name) {
  int index;

  index = FindCustomLevel(&levels, name);
  if (index >= 0) { ForgetLevelDownload(levels.online_ids[index], name); }
  if (SDL_strcmp(last_built_level, name) == 0) { ForgetLevelBuildResult(); }
}

static void DeleteLevelSaidYesTo(const char *repo) {
  const char *name;

  name = DrawLevelDeletePopup();
  if (!name) { return; }
  ForgetResultsOf(name);
  DeleteAskedLevel(repo);
  LoadLevelsSection(repo);
  ListSettingsLevels(repo);
}

static void DrawYourLevels(const char *repo) {
  DrawYourLevelsIntro(repo);
  if (!AreToolsBuilt(repo)) { DrawToolsMissing(repo); }
  igSpacing();
  DrawLevelTable(repo, CanBuildLevels(repo));
  DeleteLevelSaidYesTo(repo);
  DrawLevelDeleteProblem();
  DrawLevelResults();
}

static void DrawOnlineLevels(const char *repo) {
  DrawOnlineLevelsSection(repo);
  DrawLevelResults();
}

static void DrawLevelsTab(const char *name, void (*draw)(const char *repo), const char *repo) {
  if (!igBeginTabItem(name, 0, 0)) { return; }
  igSpacing();
  draw(repo);
  igEndTabItem();
}

void DrawLevelsSection(const char *repo) {
  CheckUpdatesOnce(repo);
  if (!igBeginTabBar("levels_tabs", 0)) { return; }
  DrawLevelsTab("View local levels", DrawYourLevels, repo);
  DrawLevelsTab("Browse online levels", DrawOnlineLevels, repo);
  igEndTabBar();
}
