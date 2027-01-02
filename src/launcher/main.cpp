/*
 * the launcher: sets up settings.cfg, checks the game's files, starts the
 * game, the level editor and the level builder, and says when a newer release
 * is out and what's new (see doc/launcher.md)
 */
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#define CIMGUI_USE_SDL
#define CIMGUI_USE_OPENGL2
#include "cimgui.h"
#include "cimgui_impl.h"
#include "paths.h"
#include "game_section.h"
#include "settings_section.h"
#include "editor_section.h"
#include "levels_section.h"
#include "online_levels_section.h"
#include "controls_section.h"
#include "help_section.h"
#include "announcements_section.h"
#include "version_corner.h"
#include "ui.h"
#include "version.h"
#include "recording_folders.h"
#include "old_recordings.h"
#include "pc/gamepad.h"
#include "pc/recording_names.h"
#include "pc/release_version.h"

#define WINDOW_WIDTH  720
#define WINDOW_HEIGHT 920 /* the controls tab's 16 rows, its group headings and its tabs */

static SDL_Window *window;
static SDL_GLContext gl_context;
static char repo[PATH_MAX_LEN]; /* the repo folder, above the launcher's build folder */

static int OpenLauncherWindow() {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) { return 0; }
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); /* for the model picker's preview */
  window = SDL_CreateWindow("Crash 1 N-Hanced launcher",
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    WINDOW_WIDTH, WINDOW_HEIGHT,
    SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
  if (!window) { return 0; }
  gl_context = SDL_GL_CreateContext(window);
  SDL_GL_SetSwapInterval(1);
  igCreateContext(0);
  igGetIO()->IniFilename = 0; /* don't write an imgui.ini */
  LoadLauncherFonts();
  SetLauncherStyle();
  ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
  ImGui_ImplOpenGL2_Init();
  return 1;
}

static void CloseLauncherWindow() {
  ImGui_ImplOpenGL2_Shutdown();
  ImGui_ImplSDL2_Shutdown();
  igDestroyContext(0);
  SDL_GL_DeleteContext(gl_context);
  SDL_DestroyWindow(window);
  SDL_Quit();
}

/* open a plugged in controller (also sent for ones there at startup), and close an unplugged one */
static void HandleControllerPlug(const SDL_Event *e) {
  SDL_GameController *controller;

  if (e->type == SDL_CONTROLLERDEVICEADDED && SDL_IsGameController(e->cdevice.which)) {
    SDL_GameControllerOpen(e->cdevice.which);
  }
  if (e->type == SDL_CONTROLLERDEVICEREMOVED) {
    controller = SDL_GameControllerFromInstanceID(e->cdevice.which);
    if (controller) { SDL_GameControllerClose(controller); }
  }
}

/* give a controller press to the controls tab; returns 1 if it took it */
static int TakeControllerPress(const SDL_Event *e) {
  int trigger;

  if (e->type == SDL_CONTROLLERBUTTONDOWN) { return TakeControlsPadPress(e->cbutton.button); }
  if (e->type != SDL_CONTROLLERAXISMOTION) { return 0; }
  trigger = GamepadPulledTrigger(e->caxis.axis, e->caxis.value);
  if (trigger == -1) { return 0; }
  return TakeControlsPadPress(trigger);
}

/* handle the window's events; returns 0 once it has been closed */
static int HandleEvents() {
  SDL_Event e;

  while (SDL_PollEvent(&e)) {
    HandleControllerPlug(&e);
    if (e.type == SDL_KEYDOWN && TakeControlsKeyPress(e.key.keysym.scancode)) { continue; }
    if (TakeControllerPress(&e)) { continue; }
    ImGui_ImplSDL2_ProcessEvent(&e);
    if (e.type == SDL_QUIT) { return 0; }
  }
  return 1;
}

static void DrawTab(const char *name, void (*draw)(const char *repo)) {
  if (!igBeginTabItem(name, 0, 0)) { return; }
  igSpacing();
  draw(repo);
  igEndTabItem();
}

static void DrawNewsTab() {
  if (!BeginNoticeTab("News", IsNewsWaiting())) { return; }
  igSpacing();
  DrawAnnouncementsSection();
  igEndTabItem();
}

/* the sections beside the game's, a tab each */
static void DrawTabs() {
  if (!igBeginTabBar("sections", 0)) { return; }
  DrawTab("Settings", DrawSettingsSection);
  DrawTab("Controls", DrawControlsSection);
  DrawTab("Levels", DrawLevelsSection);
  DrawTab("Level editor", DrawEditorSection);
  DrawNewsTab();
  DrawTab("Help", DrawHelpSection);
  igEndTabBar();
}

/* the launcher's one imgui window, filling the sdl window */
static void DrawLauncher() {
  ImGuiViewport *viewport;
  ImGuiWindowFlags flags;

  viewport = igGetMainViewport();
  igSetNextWindowPos(viewport->WorkPos, 0, (ImVec2){0,0});
  igSetNextWindowSize(viewport->WorkSize, 0);
  flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize
    | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove
    | ImGuiWindowFlags_NoSavedSettings; /* a scroll bar if it doesn't fit */
  igBegin("launcher", 0, flags);
  DrawVersionCorner(); /* first: it draws on the right of the line the game section's heading starts */
  DrawGameSection(repo);
  igSpacing();
  igSpacing();
  DrawTabs();
  igEnd();
}

static void DrawFrame() {
  ImGuiIO *io;

  ImGui_ImplOpenGL2_NewFrame();
  ImGui_ImplSDL2_NewFrame();
  igNewFrame();
  UpdateSettingsSection(repo);
  UpdateEditorSection();
  UpdateLevelsSection(repo);
  UpdateOnlineLevelsSection();
  FollowNewerRelease();
  UpdateAnnouncementsSection();
  DrawLauncher();
  igRender();
  io = igGetIO();
  glViewport(0, 0, static_cast<int>(io->DisplaySize.x), static_cast<int>(io->DisplaySize.y));
  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  ImGui_ImplOpenGL2_RenderDrawData(igGetDrawData());
  SDL_GL_SwapWindow(window);
}

static void BringOlderRecordingsUpToDate(const char *repo) {
  char recordings_dir[PATH_MAX_LEN];

  JoinPath(recordings_dir, sizeof(recordings_dir), repo, "build/" REPLAY_DIR);
  MoveLooseRecordingsIntoFolders(recordings_dir);
  ConvertOldRecordings(recordings_dir);
}

int main(int argc, char *argv[]) {
  /* Crash_1_N-Hanced --version prints the version it was built as, and an empty
     line for a build that isn't a release. the release script reads it; on
     windows it only shows when read by a program or piped (| more), as the
     launcher has no console */
  if (IsVersionAsked(argc, argv)) {
    printf("%s\n", ReleaseVersion());
    return 0;
  }
  if (!FindRepoFolder(repo, sizeof(repo))) {
    SDL_strlcpy(repo, ".", sizeof(repo)); /* assume it's run from its own folder, the project's */
  }
  BringOlderRecordingsUpToDate(repo);
  LoadGameSection(repo);
  LoadSettingsSection(repo);
  LoadControlsSection(repo);
  LoadLevelsSection(repo);
  if (!OpenLauncherWindow()) {
    fprintf(stderr, "could not open the launcher's window: %s\n", SDL_GetError());
    return 1;
  }
  StartReleaseCheck(repo);
  StartAnnouncementsSection(repo);
  ReadLauncherBuiltTime(repo);
  while (HandleEvents()) {
    DrawFrame();
  }
  CloseSettingsSection(repo);
  CloseEditorSection();
  StopNewerRelease();
  StopLevelsSection();
  StopOnlineLevelsSection();
  StopAnnouncementsSection();
  CloseLauncherWindow();
  return 0;
}
