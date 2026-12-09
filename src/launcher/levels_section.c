/*
 * the launcher's levels tab: every custom level, built or not, each with a
 * Build button running build-level in the background, so a level source
 * dropped into level_src/ builds without node or the level editor. a downloaded
 * level with a newer version online (c1x_tools check-level-updates, run when the
 * tab first opens) gets an Update button too
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "levels_section.h"
#include "level_build.h"
#include "level_download_section.h"
#include "tools.h"
#include "levels.h"
#include "level_updates.h"
#include "help.h"
#include "online_levels_section.h"
#include "command.h"
#include "paths.h"
#include "settings_section.h"
#include "game_section.h"
#include "ui.h"

#define STATUS_WIDTH 100.0f
#define ROW_BUTTON_MARGIN 12.0f
#define DELETE_POPUP "Delete level?"
#define DELETE_POPUP_WRAP 420.0f
#define DELETE_COLOUR         ((ImVec4){0.6f, 0.22f, 0.2f, 1.0f})
#define DELETE_HOVERED_COLOUR ((ImVec4){0.75f, 0.28f, 0.25f, 1.0f})
#define DELETE_ACTIVE_COLOUR  ((ImVec4){0.85f, 0.32f, 0.28f, 1.0f})
#define CHECK_AGAIN "Check again"
#define OPEN_LEVELS_FOLDER "Open levels folder"
#define BUILT_COLOUR       ((ImVec4){0.45f, 0.8f, 0.5f, 1.0f})
#define OUT_OF_DATE_COLOUR ((ImVec4){0.95f, 0.75f, 0.35f, 1.0f})
#define TITLE_SCREEN_BADGE_COLOUR ((ImVec4){0.2f, 0.42f, 0.7f, 1.0f})

static custom_levels levels;
static background_command build;
static background_command update_check;
static level_updates updates;
static int has_checked_updates;
static char building[SETTINGS_BOOT_LEVEL_MAX+1]; /* the level last built */
static int play_after_build; /* whether the game starts once the build works */
static char to_delete[SETTINGS_BOOT_LEVEL_MAX+1]; /* the level Delete asks about */
static char to_delete_title[LEVEL_TITLE_MAX + SETTINGS_BOOT_LEVEL_MAX + 4];
static int is_delete_asked; /* whether Delete was just clicked, to open its popup */
static char delete_problem[LEVEL_TITLE_MAX + SETTINGS_BOOT_LEVEL_MAX + 100]; /* why the last delete didn't finish, or "" */
static char problem[PATH_MAX_LEN + 64];          /* why it couldn't start, or "" */
static char play_build_problem[PATH_MAX_LEN + 64];     /* why Play's build didn't start the game, or "" */

void LoadLevelsSection(const char *repo) {
  ListCustomLevels(repo, &levels);
}

int StartLevelBuild(const char *repo, const char *level) {
  char command[PATH_MAX_LEN + 64];
  int has_command;

  SDL_strlcpy(building, level, sizeof(building));
  play_after_build = 0;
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

/* once a build finishes, the levels it made are listed here and for
   boot_level, and a level that built is the one the title screen's CUSTOM LEVEL starts */
void UpdateLevelsSection(const char *repo) {
  FollowLevelUpdates();
  FollowLevelDownload(repo);
  if (!UpdateBackgroundCommand(&build)) { return; }
  LoadLevelsSection(repo);
  ListSettingsLevels(repo);
  if (build.exit_code == 0) { BootIntoLevel(repo, building); }
  if (build.exit_code == 0 && play_after_build) { SaveAndStartGame(repo); }
  if (build.exit_code != 0 && play_after_build) {
    SDL_snprintf(play_build_problem, sizeof(play_build_problem),
      "%s didn't build, so the game wasn't started: the Levels tab says why.", building);
  }
  play_after_build = 0;
}

/* whether the level called name is built first, as it isn't built or is out of date */
static int IsBuiltBeforePlay(const char *repo, const char *name) {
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
  if (IsBuiltBeforePlay(repo, level)) {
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

static int IsBuilding(int index) {
  return IsBackgroundCommandRunning(&build) && SDL_strcmp(building, levels.names[index]) == 0;
}

/* whether it's built, or what's being done to it */
static void DrawStatus(int index, int level_id) {
  const char *status;

  status = CustomLevelStatus(&levels, index);
  if (IsBuilding(index)) {
    igText("building...");
  } else if (level_id && IsDownloadingLevel(level_id)) {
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

static float PlayWidth(void) { return RowButtonWidth("Play"); }
static float BuildWidth(void) { return RowButtonWidth("Rebuild"); }
static float UpdateWidth(void) { return RowButtonWidth("Update"); }
static float DeleteWidth(void) { return RowButtonWidth("Delete"); }

/* puts the level on the title screen, then starts the game */
static void DrawPlayButton(const char *repo, int index) {
  int needs_build;

  needs_build = NeedsBuildBeforePlay(&levels, index);
  igBeginDisabled(!CanPlayLevel(repo, levels.names[index]));
  if (igButton("Play", (ImVec2){PlayWidth(), 0})) { PlayLevel(repo, levels.names[index]); }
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

/* a red button, for deleting; whether it was clicked */
static int DrawDeleteColouredButton(float width) {
  int clicked;

  igPushStyleColor_Vec4(ImGuiCol_Button, DELETE_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_ButtonHovered, DELETE_HOVERED_COLOUR);
  igPushStyleColor_Vec4(ImGuiCol_ButtonActive, DELETE_ACTIVE_COLOUR);
  clicked = igButton("Delete", (ImVec2){width, 0});
  igPopStyleColor(3);
  return clicked;
}

/* a level that comes with the game stays */
static int CanDelete(int index) {
  return levels.kinds[index] != LEVEL_COMES_WITH_C1X;
}

/* what Delete's popup calls the level: its title, and its folder's name if
   another level has the same title */
static void DeleteTitle(int index) {
  if (SharesTitle(&levels, index)) {
    SDL_snprintf(to_delete_title, sizeof(to_delete_title), "%s (%s)", levels.titles[index],
      levels.names[index]);
  } else {
    SDL_strlcpy(to_delete_title, levels.titles[index], sizeof(to_delete_title));
  }
}

/* asks before deleting, in a popup DrawDeletePopup opens */
static void DrawDeleteButton(int index) {
  igBeginDisabled(IsLevelBuilding());
  if (DrawDeleteColouredButton(DeleteWidth())) {
    SDL_strlcpy(to_delete, levels.names[index], sizeof(to_delete));
    DeleteTitle(index);
    is_delete_asked = 1;
  }
  igEndDisabled();
  DrawTooltip("Delete this level's folder and its build.");
}

/* while the check runs, its levels may be out of date: one just updated is still listed */
static void DrawUpdateButton(const char *repo, int index, int level_id) {
  igBeginDisabled(!CanBuildLevels(repo) || IsCheckingLevelUpdates());
  if (igButton("Update", (ImVec2){UpdateWidth(), 0})) {
    StartLevelDownload(repo, level_id, levels.titles[index]);
  }
  igEndDisabled();
  DrawTooltip("A newer version is online: download and build it. "
    "Changes you've made to this level are lost.");
}

static void DrawTitleScreenBadge(void) {
  igSameLine(0, -1);
  DrawBadge("On title screen", TITLE_SCREEN_BADGE_COLOUR, "CUSTOM LEVEL on the game's title "
    "screen starts this level. Play or build another to put it there instead.");
}

/* its title, with its folder's name after it when another level has the same
   title, and tagged if it's on the title screen */
static void DrawLevelName(int index) {
  igText("%s", levels.titles[index]);
  if (SharesTitle(&levels, index)) {
    igSameLine(0, -1);
    igTextDisabled("%s", levels.names[index]);
  }
  if (SDL_strcmp(levels.names[index], TitleScreenLevel()) == 0) { DrawTitleScreenBadge(); }
}

/* Play and Rebuild show on the row under the mouse; Update always shows */
static void DrawLevelRow(const char *repo, int index, int can_build, int has_updates) {
  int level_id, is_hovered;

  level_id = UpdatableLevelId(&updates, levels.names[index]);
  BeginLevelListRow();
  is_hovered = IsLevelListRowHovered();
  DrawLevelName(index);
  igTableNextColumn();
  DrawStatus(index, level_id);
  igTableNextColumn();
  igPushID_Int(index);
  if (is_hovered) { DrawPlayButton(repo, index); }
  igTableNextColumn();
  if (is_hovered) { DrawBuildButton(repo, index, can_build); }
  igTableNextColumn();
  if (is_hovered && CanDelete(index)) { DrawDeleteButton(index); }
  if (has_updates) { igTableNextColumn(); }
  if (level_id) { DrawUpdateButton(repo, index, level_id); }
  igPopID();
}

static int HasAnyUpdate(void) {
  int i;

  for (i = 0; i < levels.count; i++) {
    if (UpdatableLevelId(&updates, levels.names[i])) { return 1; }
  }
  return 0;
}

/* the Update column is only there when a level has an update */
static void DrawLevelTable(const char *repo, int can_build) {
  int has_updates, i;

  has_updates = HasAnyUpdate();
  if (!BeginLevelList("custom_levels", has_updates ? 6 : 5)) { return; }
  igTableSetupColumn("name", ImGuiTableColumnFlags_WidthStretch, 0, 0);
  igTableSetupColumn("status", ImGuiTableColumnFlags_WidthFixed, STATUS_WIDTH, 0);
  igTableSetupColumn("play", ImGuiTableColumnFlags_WidthFixed, PlayWidth(), 0);
  igTableSetupColumn("build", ImGuiTableColumnFlags_WidthFixed, BuildWidth(), 0);
  igTableSetupColumn("delete", ImGuiTableColumnFlags_WidthFixed, DeleteWidth(), 0);
  if (has_updates) {
    igTableSetupColumn("update", ImGuiTableColumnFlags_WidthFixed, UpdateWidth(), 0);
  }
  for (i = 0; i < levels.count; i++) {
    if (StartsLevelKind(&levels, i)) {
      DrawLevelListGroup(LevelKindTitle(levels.kinds[i]));
    }
    DrawLevelRow(repo, i, can_build, has_updates);
  }
  if (levels.count == 0) {
    DrawLevelListNote("No levels yet: download one from Online levels, make one in the "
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

/* how the last build went, once it's finished, in a line */
static void DrawLevelBuildResult(void) {
  if (problem[0]) {
    igTextColored(PROBLEM_COLOUR, "%s", problem);
  } else if (IsBackgroundCommandRunning(&build)) {
    return;
  } else if (build.output[0] && build.exit_code != 0) {
    igTextColored(PROBLEM_COLOUR, "%s didn't build; the Levels tab's output says why.", building);
  } else if (build.output[0]) {
    igText("Built %s, and put it on the title screen.", building);
  }
}

void DrawLevelBuildStatus(void) {
  if (IsBackgroundCommandRunning(&build)) {
    igText("Building %s...", building);
  } else {
    DrawLevelBuildResult();
  }
}

static void CheckUpdatesOnce(const char *repo) {
  if (has_checked_updates || !AreToolsBuilt(repo)) { return; }
  has_checked_updates = 1;
  CheckLevelUpdates(repo);
}

static void DrawCheckAgainButton(const char *repo) {
  if (igButton(CHECK_AGAIN, (ImVec2){0, 0})) {
    delete_problem[0] = 0;
    LoadLevelsSection(repo);
    CheckLevelUpdates(repo);
  }
  DrawTooltip("Look for new level sources in level_src/, ones saved since they were built, "
    "and newer versions of downloaded levels.");
}

/* what the levels are for, with Check again and Open levels folder on its right */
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

/* how the last build or download went, under whichever list is open */
static void DrawLevelResults(void) {
  DrawLevelBuildResult();
  if (DidBackgroundCommandFail(&build)) { DrawCommandOutput("build_output", &build); }
  DrawLevelDownloadStatus();
}

/* so nothing under the lists says the deleted level was built or downloaded */
static void ForgetResultsOf(const char *name) {
  int index;

  index = FindCustomLevel(&levels, name);
  if (index >= 0) { ForgetLevelDownload(levels.online_ids[index]); }
  if (IsBackgroundCommandRunning(&build) || SDL_strcmp(building, name) != 0) { return; }
  build.output[0] = 0;
  problem[0] = 0;
}

static void DeleteLevel(const char *repo) {
  delete_problem[0] = 0;
  ForgetResultsOf(to_delete);
  if (!DeleteCustomLevel(repo, to_delete)) {
    SDL_snprintf(delete_problem, sizeof(delete_problem), "Couldn't delete all of %s: "
      "a file in its folder may be open in another program.", to_delete_title);
  }
  TakeLevelOffTitleScreen(repo, to_delete);
  LoadLevelsSection(repo);
  ListSettingsLevels(repo);
}

static void DrawDeletePopupButtons(const char *repo) {
  if (DrawDeleteColouredButton(BUTTON_WIDTH)) {
    DeleteLevel(repo);
    igCloseCurrentPopup();
  }
  igSameLine(0, -1);
  if (igButton("Cancel", (ImVec2){BUTTON_WIDTH, 0})) { igCloseCurrentPopup(); }
}

static void DrawDeletePopup(const char *repo) {
  if (is_delete_asked) { igOpenPopup_Str(DELETE_POPUP, 0); }
  is_delete_asked = 0;
  if (!igBeginPopupModal(DELETE_POPUP, 0, ImGuiWindowFlags_AlwaysAutoResize)) { return; }
  igText("Delete %s?", to_delete_title);
  igPushTextWrapPos(DELETE_POPUP_WRAP);
  igTextUnformatted("Its folder in level_src/ and its build are deleted for good.", 0);
  igPopTextWrapPos();
  igSpacing();
  DrawDeletePopupButtons(repo);
  igEndPopup();
}

static void DrawYourLevels(const char *repo) {
  DrawYourLevelsIntro(repo);
  if (!AreToolsBuilt(repo)) { DrawToolsMissing(repo); }
  igSpacing();
  DrawLevelTable(repo, CanBuildLevels(repo));
  DrawDeletePopup(repo);
  if (delete_problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", delete_problem); }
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

/* a tab each for your levels and those online */
void DrawLevelsSection(const char *repo) {
  CheckUpdatesOnce(repo);
  if (!igBeginTabBar("levels_tabs", 0)) { return; }
  DrawLevelsTab("Your levels", DrawYourLevels, repo);
  DrawLevelsTab("Online levels", DrawOnlineLevels, repo);
  igEndTabBar();
}
