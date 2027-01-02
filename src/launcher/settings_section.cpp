/*
 * the launcher's settings section: a field for each setting in
 * settings.cfg (see doc/settings.md), saved as soon as one changes. it reloads
 * settings.cfg when something else changes it: the level editor's Build + boot
 */
#include <float.h>
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "settings_section.h"
#include "ui.h"
#include "settings_file.h"
#include "levels.h"
#include "levels_section.h"
#include "paths.h"
#include "outfit_edit.h"
#include "model_list.h"
#include "model_preview.h"
#include "extract_section.h"

#define NUMBER_WIDTH 160.0f
#define SLIDER_WIDTH 320.0f
#define BOOT_LEVEL_WIDTH 240.0f
#define COLOUR_LIST_WIDTH 140.0f
#define MODEL_COLUMNS 3
#define MODEL_BUTTON_WIDTH 160.0f
#define MODEL_LIST_ROWS 12 /* in view at once: a list of more scrolls */
#define SWATCH_GAP 2.0f
#define NO_COLOUR -1
#define NO_BOOT_LEVEL "none"
#define CHANGE_CHECK_MS 500 /* how often to look for settings.cfg changing */


static pc_settings settings;
static pc_settings saved;     /* what settings.cfg had when last loaded or saved */
static Uint32 last_change_check;
static custom_levels levels;
static pc_settings last_failed; /* what last couldn't be saved; the loaded settings until a save fails */
static char save_problem[PATH_MAX_LEN + 64]; /* why the last save failed, or "" */
static outfit_edit popup_edit;
static int popup_just_opened; /* so it opens on the tab of the player's model */
static int scroll_to_model; /* so its tab's list is scrolled to the model, or to what's missing for it */

#define PREVIEW_HEIGHT 200 /* the picked model's preview, under a tab's models */


static void SettingsPath(const char *repo, char *path, size_t size) {
  JoinPath(path, size, repo, "settings.cfg");
}

/* read settings.cfg, creating it from settings.example.cfg if there isn't
   one, and list the custom levels */
void LoadSettingsSection(const char *repo) {
  char path[PATH_MAX_LEN];

  SettingsPath(repo, path, sizeof(path));
  if (ReadSettingsFile(path, &settings)) { saved = last_failed = settings; }
  else { SaveSettingsSection(repo); } /* the defaults */
  ListSettingsLevels(repo);
}

void ListSettingsLevels(const char *repo) {
  ListCustomLevels(repo, &levels);
}

const char *TitleScreenLevel(void) {
  return settings.boot_level;
}

void BootIntoLevel(const char *repo, const char *level) {
  SDL_strlcpy(settings.boot_level, level, sizeof(settings.boot_level));
  SaveSettingsSection(repo);
}

void TakeLevelOffTitleScreen(const char *repo, const char *level) {
  if (SDL_strcmp(settings.boot_level, level) == 0) { settings.boot_level[0] = 0; }
  if (!AreSettingsEqual(&settings, &saved)) { SaveSettingsSection(repo); }
}

/* write the settings to settings.cfg; returns 0 (saying why) if it can't */
int SaveSettingsSection(const char *repo) {
  char path[PATH_MAX_LEN], example_path[PATH_MAX_LEN];

  SettingsPath(repo, path, sizeof(path));
  JoinPath(example_path, sizeof(example_path), repo, "settings.example.cfg");
  if (!SaveSettingsFile(path, example_path, &settings)) {
    last_failed = settings;
    SDL_snprintf(save_problem, sizeof(save_problem), "Couldn't save %s.", path);
    return 0;
  }
  saved = settings;
  save_problem[0] = 0;
  return 1;
}

static int HasUnsavedChanges(void) {
  return !AreSettingsEqual(&settings, &saved);
}

static void SaveChangedSettings(const char *repo) {
  if (SettingsNeedSaving(&settings, &saved, &last_failed)) { SaveSettingsSection(repo); }
}

void CloseSettingsSection(const char *repo) {
  SaveChangedSettings(repo);
}

/* save what's changed, unless a field is still being dragged or typed in, so it
   saves once that ends; and reload settings.cfg if something else changed it,
   unless that would lose changes made here that aren't saved yet */
void UpdateSettingsSection(const char *repo) {
  char path[PATH_MAX_LEN];
  pc_settings on_disk;

  if (!igIsAnyItemActive()) { SaveChangedSettings(repo); }
  if (SDL_GetTicks() - last_change_check < CHANGE_CHECK_MS) { return; }
  last_change_check = SDL_GetTicks();
  if (HasUnsavedChanges()) { return; }
  SettingsPath(repo, path, sizeof(path));
  ReadSettingsFile(path, &on_disk);
  if (!AreSettingsEqual(&on_disk, &saved)) { LoadSettingsSection(repo); }
}

static void DrawOnOff(const char *label, int *setting, const char *tooltip) {
  if (DrawToggle(label, *setting != 0, tooltip)) { *setting = !*setting; }
}

/* a row of a number box, greyed out when it doesn't apply */
static void DrawNumberRow(const char *label, uint32_t *setting, uint32_t step,
  uint32_t max, int applies, const char *tooltip) {
  uint32_t step_fast;

  BeginLabelled(label, tooltip);
  step_fast = step * 10;
  igSetNextItemWidth(NUMBER_WIDTH);
  igPushID_Str(label);
  igBeginDisabled(!applies);
  if (igInputScalar("##number", ImGuiDataType_U32, setting, &step, &step_fast, "%u", 0)) {
    if (*setting > max) { *setting = max; }
  }
  igEndDisabled();
  igPopID();
  DrawTooltip(tooltip);
}

static void DrawStepArrow(const char *id, ImGuiDir dir, uint32_t *setting, int step,
  uint32_t min, uint32_t max) {
  igPushButtonRepeat(true);
  if (igArrowButton(id, dir)) { *setting = StepSetting(*setting, step, min, max); }
  igPopButtonRepeat();
  DrawTooltip(step > 0 ? "One more." : "One less.");
}

/* ctrl+click the slider to type a value, still kept in range */
static void DrawSliderRow(const char *label, uint32_t *setting, uint32_t min,
  uint32_t max, const char *tooltip) {
  BeginLabelled(label, tooltip);
  igPushID_Str(label);
  DrawStepArrow("##less", ImGuiDir_Left, setting, -1, min, max);
  igSameLine(0, -1);
  igSetNextItemWidth(SLIDER_WIDTH);
  igSliderScalar("##slider", ImGuiDataType_U32, setting, &min, &max, "%u",
    ImGuiSliderFlags_AlwaysClamp);
  DrawTooltip(tooltip);
  igSameLine(0, -1);
  DrawStepArrow("##more", ImGuiDir_Right, setting, 1, min, max);
  igPopID();
}

static void DrawBootLevelChoice(const char *name, const char *level) {
  bool selected;

  selected = SDL_strcmp(settings.boot_level, level) == 0;
  if (igSelectable_Bool(name, selected, 0, (ImVec2){0,0})) {
    SDL_strlcpy(settings.boot_level, level, sizeof(settings.boot_level));
  }
  if (selected) { igSetItemDefaultFocus(); }
}

/* a level that isn't built builds when chosen, and is then the boot level */
static void DrawUnbuiltLevelChoice(const char *repo, const char *label, const char *level) {
  int can_build = CanBuildLevels(repo);

  igBeginDisabled(!can_build);
  if (igSelectable_Bool(label, false, 0, (ImVec2){0,0})) { StartLevelBuild(repo, level); }
  igEndDisabled();
}

static void DrawLevelKindHeading(level_kind kind) {
  igSeparator();
  igTextDisabled("%s", LevelKindTitle(kind));
}

static void DrawCustomLevelChoice(const char *repo, int index) {
  char label[LEVEL_TITLE_MAX + 16]; /* its title, and that it isn't built */

  CustomLevelLabel(&levels, index, label, sizeof(label));
  if (levels.built[index]) {
    DrawBootLevelChoice(label, levels.names[index]);
  } else {
    DrawUnbuiltLevelChoice(repo, label, levels.names[index]);
  }
}

/* what the boot level dropdown shows for the current boot_level: its label as
   the dropdown lists it, or, if it isn't a level there is, its name, not built */
static void BootLevelPreview(char *preview, size_t size) {
  int at;

  if (!settings.boot_level[0]) {
    SDL_strlcpy(preview, NO_BOOT_LEVEL, size);
    return;
  }
  at = FindCustomLevel(&levels, settings.boot_level);
  if (at < 0) {
    SDL_snprintf(preview, size, "%s (not built)", settings.boot_level);
    return;
  }
  CustomLevelLabel(&levels, at, preview, size);
}

static const char boot_level_tooltip[] =
  "The level that CUSTOM LEVEL on the game's title screen starts. Choosing one that isn't built builds it first.";

static void DrawBootLevel(const char *repo) {
  char preview[64];
  int i;

  BeginLabelled("Level on title screen", boot_level_tooltip);
  BootLevelPreview(preview, sizeof(preview));
  igSetNextItemWidth(BOOT_LEVEL_WIDTH);
  if (igBeginCombo("##boot_level", preview, 0)) {
    DrawBootLevelChoice(NO_BOOT_LEVEL, "");
    for (i = 0; i < levels.count; i++) {
      if (StartsLevelKind(&levels, i)) { DrawLevelKindHeading(levels.kinds[i]); }
      DrawCustomLevelChoice(repo, i);
    }
    igEndCombo();
  }
  DrawTooltip(boot_level_tooltip);
  DrawLevelBuildStatus();
}

static void DrawDebugInfoFields(void) {
  DrawGroupTitle("Debug info");
  BeginToggles();
  DrawOnOff("FPS display", &settings.fps_display,
    "Shows an FPS counter in the top right corner.");
  DrawOnOff("Speed display", &settings.speed_display,
    "Show how fast Crash is moving in the top right corner.");
  DrawOnOff("Spin display", &settings.spin_display,
    "Show how many spins Crash has left in the top right corner.");
}

static const char *GetGemlessSavingTooltip(void) {
  if (!settings.memory_card) { return "Turn on Memory card to use this."; }
  return "Finishing any level offers the save screen, not just a gem or a bonus round.";
}

static void DrawGemlessSavingToggle(void) {
  igBeginDisabled(!settings.memory_card);
  DrawOnOff("Gemless saving", &settings.gemless_saving, GetGemlessSavingTooltip());
  igEndDisabled();
}

static void DrawQualityOfLifeFields(void) {
  DrawGroupTitle("Quality of life");
  BeginToggles();
  DrawOnOff("Box counter", &settings.box_display,
    "Show the level's boxes count (eg 12/49) in the in-game hud");
  DrawOnOff("Shadow outline", &settings.shadow_outline,
    "Outline a player's shadow in yellow, to show where he'll land.");
  DrawOnOff("Death-proof gems", &settings.death_proof_gems,
    "Dying doesn't cost the box gem: the boxes broken and switches hit before the last checkpoint "
    "stay that way. In Lights Out and Fumbling in the Dark, a death gives back the mask you had at "
    "the last checkpoint.");
  DrawOnOff("Time trials", &settings.time_trials,
    "A clock stands at the start of each level. Running into it doesn't start a timer yet. "
    "Bosses, bonus rounds and co-op have none.");
  DrawOnOff("Memory card", &settings.memory_card,
    "Lets the game's own save and load screens save your progress, to files in the memory_card folder.");
  DrawGemlessSavingToggle();
  DrawOnOff("Skip splash screens", &settings.skip_splash_screens,
    "Go straight to the main menu when the game starts.");
  DrawOnOff("Skip loading screen", &settings.skip_loading_screen,
    "Don't show each level's loading screen while it loads.");
  DrawNumberRow("Loading screen time (ms)", &settings.loading_screen_min_ms,
    100, SETTINGS_LOADING_SCREEN_MAX_MS, !settings.skip_loading_screen,
    "Minimum loading screen time: keep the loading screen up for at least this long. 0 shows it only while loading.");
}

static void DrawFixesFields(void) {
  DrawGroupTitle("Fixes");
  BeginToggles();
  DrawOnOff("Fix model draw order", &settings.fix_model_draw_order,
    "Draw 3D models in front of or behind each other by their actual depth.");
  DrawOnOff("Fix spinning + jumping off a ledge", &settings.spin_ledge_jump,
    "In the original, once a spin carries Crash off a ledge (such as one he landed on mid-spin), "
    "he can't jump until the spin ends. This lets him jump for a moment after leaving the ledge, "
    "as he can when walking off one.");
}

#define FILES_RECHECK_MS 1000 /* how long a look for a crash 2 or 3 model's files holds, unless an extraction ends */

/* a look for a model's files, by when it was made */
typedef struct {
  player_model model;
  int missing;
  Uint32 at;
  int made;
} files_look;

static files_look tab_looks[STANDIN_CRASH_3 + 1], summary_looks[2], slide_look; /* a tab's by game */

static void ForgetFileLooks(void) {
  SDL_memset(tab_looks, 0, sizeof(tab_looks));
  SDL_memset(summary_looks, 0, sizeof(summary_looks));
  SDL_memset(&slide_look, 0, sizeof(slide_look));
}

static int FilesMissing(const char *repo, const player_model *model, files_look *look) {
  char name[64], path[PATH_MAX_LEN];

  if (look->made && StandInModelsEqual(&look->model, model) && SDL_GetTicks() - look->at < FILES_RECHECK_MS) {
    return look->missing;
  }
  StandInSequelLevelPath(model, name, sizeof(name));
  JoinPath(path, sizeof(path), repo, name);
  look->model = *model;
  look->missing = !IsFileThere(path);
  look->at = SDL_GetTicks();
  look->made = 1;
  return look->missing;
}

/* one unfinished has perhaps put the model's own file there already */
static int NeedsExtraction(const char *repo, const player_model *model, files_look *look) {
  return IsStreamsExtractionUnfinished(model->game) || FilesMissing(repo, model, look);
}

static void DrawSequelExtraction(const char *repo, int game) {
  igTextColored(PROBLEM_COLOUR, "Crash %d's files are missing.", game);
  DrawChooseDiscImage(game);
  igSpacing();
  if (DrawExtractStreams(repo, game)) {
    ForgetModelPreview();
    ForgetFileLooks();
  }
}

static void DrawSlideExtraction(const char *repo) {
  player_model crash = {}, crash_2s = StandInSlideModel(&crash);

  if (!settings.slide) { return; }
  if (NeedsExtraction(repo, &crash_2s, &slide_look)) {
    DrawSequelExtraction(repo, crash_2s.game);
  } else {
    DrawStreamsExtracted(crash_2s.game);
  }
}

static void DrawPowersFields(const char *repo) {
  DrawGroupTitle("Powers");
  BeginToggles();
  DrawOnOff("Double jump", &settings.double_jump,
    "Press jump again in the air to jump once more, until Crash lands.");
  DrawOnOff("Hyper spin", &settings.hyper_spin,
    "Spam press square while running to speed up Crash. Be careful though, it becomes hard to control.");
  DrawOnOff("Slide", &settings.slide,
    "Crash 2's slide. Needs Crash 2's files, extracted from your own disc.");
  DrawSlideExtraction(repo);
}

static const char turn_off_coop_message[] = "Turn off couch co-op to use this.";

static const char *GetTooltipOrTurnOffCoopMessage(const char *tooltip) {
  if (settings.two_players) { return turn_off_coop_message; }
  return tooltip;
}

static void DrawFirstPersonToggle(void) {
  if (DrawToggle("First person", settings.first_person != 0, GetTooltipOrTurnOffCoopMessage(
    "See levels from Crash's eyes. The mouse or right stick looks around, "
    "and Crash moves the way you're looking. Turning it on turns third person off."))) {
    ToggleFirstPerson(&settings);
  }
}

static void DrawThirdPersonToggle(void) {
  if (DrawToggle("Third person", settings.third_person != 0, GetTooltipOrTurnOffCoopMessage(
    "See levels from just behind Crash. The mouse or right stick swings the view round him, "
    "and Crash moves the way you're looking. Turning it on turns first person off."))) {
    ToggleThirdPerson(&settings);
  }
}

static void DrawDisplayAndSoundFields(void) {
  DrawGroupTitle("Display and sound");
  BeginToggles();
  DrawOnOff("Fullscreen", &settings.fullscreen,
    "Alt+Enter or F11 switches while playing.");
  DrawOnOff("Widescreen", &settings.widescreen,
    "Levels fill the window's whole width instead of a 4:3 picture.");
  DrawOnOff("Mute", &settings.mute, "Start the game with no sound.");
  DrawSliderRow("Target frame rate", &settings.frame_rate, SETTINGS_FRAME_RATE_MIN,
    SETTINGS_FRAME_RATE_MAX,
    "Frames drawn a second. The game logic still runs at the PS1's speed, so it plays the same.");
}

static void DrawCameraFields(void) {
  DrawGroupTitle("Camera");
  BeginToggles();
  igBeginDisabled(settings.two_players);
  DrawFirstPersonToggle();
  igBeginDisabled(!settings.first_person);
  DrawOnOff("Show snout", &settings.show_snout, GetTooltipOrTurnOffCoopMessage(
    "See the tip of Crash's nose at the bottom of the first person view."));
  igEndDisabled();
  DrawThirdPersonToggle();
  igEndDisabled();
  DrawSliderRow("Look sensitivity", &settings.look_sensitivity,
    SETTINGS_LOOK_SENSITIVITY_MIN, SETTINGS_LOOK_SENSITIVITY_MAX,
    "How fast the mouse or right stick turns the view.");
}

static ImVec4 ColorToVec4(uint32_t color) {
  float rgb[3];

  ColourToFloats(color, rgb);
  return (ImVec4){ rgb[0], rgb[1], rgb[2], 1.0f };
}

static int DrawPlainSwatch(const char *id, uint32_t color) {
  ImGuiColorEditFlags flags;
  float size;

  flags = ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop;
  size = igGetFrameHeight();
  return igColorButton(id, ColorToVec4(color), flags, (ImVec2){ size, size });
}

static int ClickedOutfitSwatch(crash_outfit *outfit) {
  int i, clicked;

  clicked = NO_COLOUR;
  for (i=0;i<OUTFIT_COLOUR_COUNT;i++) {
    if (i > 0) { igSameLine(0, SWATCH_GAP); }
    if (DrawPlainSwatch(outfit_colours[i].label, *OutfitColour(outfit, i))) { clicked = i; }
    DrawTooltip(outfit_colours[i].covers);
  }
  return clicked;
}

static void DrawPresetChoice(void) {
  crash_outfit *outfit;
  int i, current;

  outfit = &popup_edit.outfit;
  current = OutfitFindPreset(outfit);
  igAlignTextToFramePadding();
  igTextUnformatted("Preset", 0);
  igSameLine(0, -1);
  igSetNextItemWidth(-FLT_MIN);
  if (igBeginCombo("##preset", OutfitPresetName(outfit), 0)) {
    for (i=0;i<outfit_preset_count;i++) {
      if (igSelectable_Bool(outfit_presets[i].name, current == i, 0, (ImVec2){ 0, 0 })) {
        *outfit = outfit_presets[i].outfit;
      }
    }
    igEndCombo();
  }
  DrawTooltip("A ready-made set of colours. Changing a colour below makes it Custom.");
}

static void DrawColourListRow(int colour_idx) {
  int picked;

  picked = popup_edit.colour_idx == colour_idx;
  igPushID_Int(colour_idx);
  if (DrawPlainSwatch("##swatch", *OutfitColour(&popup_edit.outfit, colour_idx))) {
    popup_edit.colour_idx = colour_idx;
  }
  igSameLine(0, -1);
  if (DrawLitButton(outfit_colours[colour_idx].label, picked, COLOUR_LIST_WIDTH)) {
    popup_edit.colour_idx = colour_idx;
  }
  DrawTooltip(outfit_colours[colour_idx].covers);
  igPopID();
}

static void DrawColourList(void) {
  int i;

  igBeginGroup();
  for (i=0;i<OUTFIT_COLOUR_COUNT;i++)
    DrawColourListRow(i);
  igEndGroup();
}

/* the model grid's width, its scrollbar's included, which every tab has */
static float TabWidth(void) {
  return MODEL_COLUMNS * (MODEL_BUTTON_WIDTH + igGetStyle()->ItemSpacing.x) + igGetStyle()->ScrollbarSize;
}

static float ColourListWidth(void) {
  return igGetFrameHeight() + igGetStyle()->ItemSpacing.x + COLOUR_LIST_WIDTH;
}

/* the rest of the tab, beside the colour list */
static float PickerWidth(void) {
  return TabWidth() - ColourListWidth() - 2 * igGetStyle()->ItemSpacing.x;
}

static void DrawColourPicker(void) {
  ImGuiColorEditFlags flags;
  uint32_t *color;
  float rgb[3];

  flags = ImGuiColorEditFlags_DisplayHex | ImGuiColorEditFlags_NoSidePreview;
  color = OutfitColour(&popup_edit.outfit, popup_edit.colour_idx);
  ColourToFloats(*color, rgb);
  igSetNextItemWidth(PickerWidth());
  if (igColorPicker3("##picker", rgb, flags)) { *color = ColourFromFloats(rgb); }
}

static void DrawOutfitButtons(void) {
  if (igButton("Done", (ImVec2){ BUTTON_WIDTH, 0 })) {
    OutfitEditDone(&popup_edit, &settings);
    igCloseCurrentPopup();
  }
  igSameLine(0, -1);
  if (igButton("Cancel", (ImVec2){ BUTTON_WIDTH, 0 }) || igIsKeyPressed(ImGuiKey_Escape, false)) {
    igCloseCurrentPopup();
  }
}

static void DrawModelButton(int idx, int current, int column) {
  if (column > 0) { igSameLine(0, -1); }
  if (DrawLitButton(model_list[idx].name, current == idx, MODEL_BUTTON_WIDTH)) {
    StandInParseModel(model_list[idx].value, &popup_edit.model);
    scroll_to_model = 0;
  }
  if (scroll_to_model && current == idx) {
    igSetScrollHereY(0.5f);
    scroll_to_model = 0;
  }
}

/* a game's models under a heading, a row of MODEL_COLUMNS at a time */
static void DrawModelGrid(const char *heading, int game) {
  int i, current, column;

  current = ModelListFind(&popup_edit.model);
  column = 0;
  for (i=0;i<model_list_count;i++) {
    if (!ModelListIsUnder(i, heading, game)) { continue; }
    DrawModelButton(i, current, column);
    column = (column + 1) % MODEL_COLUMNS;
  }
}

/* disabled unless crash: a model set by hand that the list hasn't opens the popup on this tab */
static void DrawCrashTab(void) {
  igBeginDisabled(!StandInIsCrash(&popup_edit.model));
  DrawPresetChoice();
  DrawColourList();
  igSameLine(0, -1);
  DrawColourPicker();
  igEndDisabled();
}

static float ModelListHeight(void) {
  return igGetFrameHeightWithSpacing() * MODEL_LIST_ROWS;
}

/* the taller of the crash tab (the preset, and the colour picker with its hex box) and a list of models with the
   preview under it */
static ImVec2 TabSize(void) {
  float crash, models;

  crash = igGetFrameHeightWithSpacing() * 2 + PickerWidth();
  models = ModelListHeight() + PREVIEW_HEIGHT;
  return (ImVec2){ TabWidth(), SDL_max(crash, models) + igGetStyle()->WindowPadding.y };
}

/* whether the picked model is one of a game's under a heading */
static int IsModelUnder(const char *heading, int game) {
  int idx;

  idx = ModelListFind(&popup_edit.model);
  return idx >= 0 && ModelListIsUnder(idx, heading, game);
}

static void DrawSequelMissing(const char *repo, const char *heading, int game) {
  if (scroll_to_model && IsModelUnder(heading, game)) {
    igSetScrollHereY(0);
    scroll_to_model = 0;
  }
  DrawSequelExtraction(repo, game);
}

/* a game's models under a heading, titled; or, while its files are missing, their extraction */
static void DrawGameModels(const char *repo, const char *heading, int game) {
  player_model first;
  char title[16];
  int idx;

  if ((idx = ModelListFirst(heading, game)) < 0) { return; }
  StandInParseModel(model_list[idx].value, &first);
  SDL_snprintf(title, sizeof(title), "Crash %d", game);
  DrawGroupTitle(title);
  igPushID_Int(game);
  if (StandInIsSequel(&first) && NeedsExtraction(repo, &first, &tab_looks[first.game]))
    DrawSequelMissing(repo, heading, game);
  else
    DrawModelGrid(heading, game);
  igPopID();
}

/* each game's models in turn, and the picked one under them */
static void DrawModelsTab(const char *repo, const char *heading) {
  int game;

  igBeginChild_Str("##list", (ImVec2){ 0, ModelListHeight() }, false, 0);
  for (game=STANDIN_CRASH_1;game<=STANDIN_CRASH_3;game++)
    DrawGameModels(repo, heading, game);
  igEndChild();
  if (!StandInIsCrash(&popup_edit.model))
    DrawModelPreview(repo, &popup_edit.model, PREVIEW_HEIGHT);
}

/* every tab the same size, so the popup doesn't change size between them */
static void DrawModelTab(const char *repo, const char *headings[], int idx, int opened_on, ImVec2 size) {
  ImGuiTabItemFlags flags;
  int open, crash_tab;

  flags = idx == opened_on ? ImGuiTabItemFlags_SetSelected : 0;
  crash_tab = ModelListIsCrashHeading(headings[idx]);
  open = igBeginTabItem(headings[idx], 0, flags);
  if (crash_tab && igIsItemClicked(ImGuiMouseButton_Left))
    StandInParseModel("crash", &popup_edit.model); /* the crash tab picks him */
  if (!open) { return; }
  igBeginChild_Str("##tab", size, false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  if (crash_tab)
    DrawCrashTab();
  else
    DrawModelsTab(repo, headings[idx]);
  igEndChild();
  igEndTabItem();
}

static void DrawModelTabs(const char *repo) {
  const char *headings[MODEL_LIST_HEADINGS_MAX];
  ImVec2 size;
  int i, count, opened_on;

  count = ModelListHeadings(headings);
  size = TabSize();
  opened_on = popup_just_opened ? ModelListHeadingOf(&popup_edit.model, headings, count) : -1;
  popup_just_opened = 0;
  if (!igBeginTabBar("##models", 0)) { return; }
  for (i=0;i<count;i++)
    DrawModelTab(repo, headings, i, opened_on, size);
  igEndTabBar();
}

static void DrawChosenModel(void) {
  char name[MODEL_LIST_NAME_MAX];

  igText("Chosen model: %s", ModelListName(&popup_edit.model, name));
  DrawTooltip("What this player looks like. Only the look changes: the hitbox and game logic stay the same as Crash's. "
    "On the hog levels a model rides the hog, or in co-op player 1 rides on player 2.");
}

/* whether it's open */
static int DrawOutfitPopup(const char *repo, const char *title) {
  if (!igBeginPopupModal(title, 0, ImGuiWindowFlags_AlwaysAutoResize)) { return 0; }
  DrawChosenModel();
  DrawModelTabs(repo);
  igSeparator();
  DrawOutfitButtons();
  igEndPopup();
  return 1;
}

static void OpenOutfitPopup(const char *title, int player_idx, int colour_idx) {
  OutfitEditOpen(&popup_edit, &settings, player_idx, colour_idx);
  popup_just_opened = 1;
  scroll_to_model = 1;
  igOpenPopup_Str(title, 0);
}

static void DrawOutfitSummary(const char *repo, const char *label, int player_idx) {
  const player_model *model = &settings.models[player_idx];
  char name[MODEL_LIST_NAME_MAX];
  int clicked;

  if (!StandInIsCrash(model)) {
    igTextUnformatted(ModelListName(model, name), 0);
    if (StandInIsSequel(model) && FilesMissing(repo, model, &summary_looks[player_idx])) {
      igSameLine(0, -1);
      igTextColored(PROBLEM_COLOUR, "(Crash %d's files are missing, so Crash is drawn)", model->game);
    }
    return;
  }
  clicked = ClickedOutfitSwatch(&settings.outfits[player_idx]);
  if (clicked != NO_COLOUR) { OpenOutfitPopup(label, player_idx, clicked); }
}

/* whether its popup is open */
static int DrawOutfit(const char *repo, const char *label, int player_idx) {
  int open;

  BeginLabelled(label, "What this player looks like: Crash in colours of your own, or another model from the game.");
  igPushID_Str(label);
  DrawOutfitSummary(repo, label, player_idx);
  igSameLine(0, -1);
  if (igSmallButton("Edit")) { OpenOutfitPopup(label, player_idx, OUTFIT_COLOUR_FUR); }
  DrawTooltip("Choose this player's model and colours.");
  open = DrawOutfitPopup(repo, label);
  igPopID();
  return open;
}

static void DrawCouchCoopToggle(void) {
  if (DrawToggle("Couch co-op", settings.two_players != 0,
    "A second Crash plays beside the first, on the Player 2 keyboard keys or a second controller. "
    "Turning it on turns first and third person off.")) {
    ToggleCouchCoop(&settings);
  }
}

static void DrawCoopFields(const char *repo) {
  int open;

  DrawGroupTitle("Co-op");
  BeginToggles();
  DrawCouchCoopToggle();
  igBeginDisabled(!settings.two_players);
  DrawOnOff("Friendly fire", &settings.friendly_fire,
    "An enemy one Crash spins hurts the other if it flies into him.");
  DrawOnOff("Last one standing", &settings.last_one_standing,
    "When one Crash dies, the other keeps playing. The fallen one follows him as a ghost until "
    "he respawns on him 3 seconds later. You only go back to the checkpoint if both die. "
    "If he plays as Crash and Crash 2's files are extracted, his ghost is Angel Crash.");
  igEndDisabled();
  open = DrawOutfit(repo, "Player 1 customization", 0);
  open = DrawOutfit(repo, "Player 2 customization", 1) || open;
  if (!open) { ForgetModelPreview(); } /* read again when a popup next opens: the game's files may be there by then */
}

int IsReplayInputsOn(void) {
  return settings.replay_inputs != 0;
}

static void DrawReplayFields(void) {
  DrawGroupTitle("Replays");
  BeginToggles();
  DrawOnOff("Replay inputs", &settings.replay_inputs,
    "Play back the newest recording in build/recorded_inputs/, with the settings it was recorded with");
  igBeginDisabled(!settings.replay_inputs);
  DrawOnOff("Show replay label", &settings.show_replay_label,
    "Show the REPLAYING INPUTS label in the top right corner, with the replay's speed and the version "
    "it was recorded on");
  igEndDisabled();
  DrawNumberRow("Replay speed", &settings.replay_speed, 1, SETTINGS_REPLAY_SPEED_MAX,
    settings.replay_inputs, "The speed replays start at: 1 is normal speed, 2 twice as fast, "
    "and 0 as fast as possible. While a replay plays, pressing keys 1-9 sets that speed, and 0 as fast as possible.");
}

static void DrawFields(const char *repo) {
  DrawBootLevel(repo);
  DrawDisplayAndSoundFields();
  DrawCameraFields();
  DrawPowersFields(repo);
  DrawQualityOfLifeFields();
  DrawFixesFields();
  DrawCoopFields(repo);
  DrawDebugInfoFields();
  DrawReplayFields();
}

void DrawSettingsSection(const char *repo) {
  DrawFields(repo);
  if (!save_problem[0] || !HasUnsavedChanges()) { return; }
  igSpacing();
  igTextColored(PROBLEM_COLOUR, "%s", save_problem);
}
