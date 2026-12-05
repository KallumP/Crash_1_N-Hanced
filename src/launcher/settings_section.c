/*
 * the launcher's settings section: a field for each setting in
 * settings.cfg (see doc/settings.md), and Save. it reloads settings.cfg when
 * something else changes it, such as the level editor's Boot button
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

#define NUMBER_WIDTH 160.0f
#define SLIDER_WIDTH 320.0f
#define BOOT_LEVEL_WIDTH 240.0f
#define COLOUR_LIST_WIDTH 140.0f
#define MODEL_COLUMNS 3
#define MODEL_BUTTON_WIDTH 160.0f
#define SWATCH_GAP 2.0f
#define NO_COLOUR -1
#define NO_BOOT_LEVEL "none"
#define CHANGE_CHECK_MS 500 /* how often to look for settings.cfg changing */

/* the labels of the tab's rows, which its label column fits */
#define CUSTOM_LEVEL_LABEL "Custom level"
#define FRAME_RATE_LABEL "Frame rate"
#define LOADING_SCREEN_TIME_LABEL "Loading screen time (ms)"
#define PLAYER_1_LABEL "Player 1 customization"
#define PLAYER_2_LABEL "Player 2 customization"
#define REPLAY_SPEED_LABEL "Replay speed"
static const char *const row_labels[] = {
  CUSTOM_LEVEL_LABEL, FRAME_RATE_LABEL, LOADING_SCREEN_TIME_LABEL,
  PLAYER_1_LABEL, PLAYER_2_LABEL, REPLAY_SPEED_LABEL,
};

static pc_settings settings;
static pc_settings saved;     /* what settings.cfg had when last loaded or saved */
static Uint32 last_change_check;
static custom_levels levels;
static char save_status[PATH_MAX_LEN + 64]; /* what Save last did, or "" */
static int save_failed;
static outfit_edit popup_edit;
static int popup_just_opened; /* so it opens on the tab of the player's model */

#define PREVIEW_HEIGHT 200 /* the picked model's preview, under a tab's models */


static void SettingsPath(const char *repo, char *path, size_t size) {
  JoinPath(path, size, repo, "settings.cfg");
}

/* read settings.cfg, creating it from settings.example.cfg if there isn't
   one, and list the custom levels */
void LoadSettingsSection(const char *repo) {
  char path[PATH_MAX_LEN];

  SettingsPath(repo, path, sizeof(path));
  if (!ReadSettingsFile(path, &settings)) { SaveSettingsSection(repo); } /* the defaults */
  saved = settings;
  ListSettingsLevels(repo);
  save_status[0] = 0;
}

void ListSettingsLevels(const char *repo) {
  ListCustomLevels(repo, &levels);
}

void BootIntoLevel(const char *repo, const char *level) {
  SDL_strlcpy(settings.boot_level, level, sizeof(settings.boot_level));
  SaveSettingsSection(repo);
}

/* write the settings to settings.cfg; returns 0 (saying why) if it can't */
int SaveSettingsSection(const char *repo) {
  char path[PATH_MAX_LEN], example_path[PATH_MAX_LEN];

  SettingsPath(repo, path, sizeof(path));
  JoinPath(example_path, sizeof(example_path), repo, "settings.example.cfg");
  save_failed = !SaveSettingsFile(path, example_path, &settings);
  if (!save_failed) { saved = settings; }
  SDL_snprintf(save_status, sizeof(save_status),
    save_failed ? "Couldn't save %s." : "Saved %s.", path);
  return !save_failed;
}

static int HasUnsavedChanges(void) {
  return !AreSettingsEqual(&settings, &saved);
}

/* reload settings.cfg if something else changed it, unless that would lose
   changes made here (Play or Save then writes those over it) */
void UpdateSettingsSection(const char *repo) {
  char path[PATH_MAX_LEN];
  pc_settings on_disk;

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

  BeginFieldRow(label, tooltip);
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

/* a row of a slider from min to max (ctrl+click to type a value, still kept in range) */
static void DrawSliderRow(const char *label, uint32_t *setting, uint32_t min,
  uint32_t max, const char *tooltip) {
  BeginFieldRow(label, tooltip);
  igSetNextItemWidth(SLIDER_WIDTH);
  igPushID_Str(label);
  igSliderScalar("##slider", ImGuiDataType_U32, setting, &min, &max, "%u",
    ImGuiSliderFlags_AlwaysClamp);
  igPopID();
  DrawTooltip(tooltip);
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

#define BOOT_LEVEL_TOOLTIP "The level that CUSTOM LEVEL on the game's title screen starts. Choosing one that isn't built builds it first."

static void DrawBootLevel(const char *repo) {
  char preview[64];
  int i;

  BeginFieldRow(CUSTOM_LEVEL_LABEL, BOOT_LEVEL_TOOLTIP);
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
  DrawTooltip(BOOT_LEVEL_TOOLTIP);
  DrawLevelBuildStatus();
}

/* rows of a label, then its field, the labels' column only as wide as the tab's
   widest label, so each field is near its label and they all line up */
static int BeginLabelledRows(const char *id) {
  return BeginFieldRowsLabelled(id, LabelColumnWidth(row_labels, SDL_arraysize(row_labels)));
}

/* the window, sound and what's shown over the game */
static void DrawGeneralFields(void) {
  DrawGroupTitle("General");
  BeginToggles();
  DrawOnOff("Fullscreen", &settings.fullscreen,
    "Alt+Enter or F11 switches while playing.");
  DrawOnOff("FPS display", &settings.fps_display,
    "Shows an FPS counter in the top right corner.");
  DrawOnOff("Mute", &settings.mute, "Start the game with no sound.");
  if (!BeginLabelledRows("general_fields")) { return; }
  DrawSliderRow(FRAME_RATE_LABEL, &settings.frame_rate, SETTINGS_FRAME_RATE_MIN,
    SETTINGS_FRAME_RATE_MAX,
    "Target frame rate: frames drawn a second. The game logic still runs at the PS1's speed, so it plays the same.");
  EndFieldRows();
}

/* changes to how the original game plays or looks */
static void DrawGameAdjustmentFields(void) {
  DrawGroupTitle("Game adjustments");
  BeginToggles();
  DrawOnOff("Box counter", &settings.box_display,
    "Show the level's boxes count (eg 12/49) in the in-game hud");
  DrawOnOff("Shadow outline", &settings.shadow_outline,
    "Outline a player's shadow in yellow, to show where he'll land.");
  DrawOnOff("Skip splash screens", &settings.skip_splash_screens,
    "Go straight to the main menu when the game starts.");
  DrawOnOff("Skip loading screen", &settings.skip_loading_screen,
    "Don't show each level's loading screen while it loads.");
  DrawOnOff("Fix model draw order", &settings.fix_model_draw_order,
    "Draw 3D models in front of or behind each other by their actual depth.");
  DrawOnOff("Fix spinning + jumping off a ledge", &settings.spin_ledge_jump,
    "In the original, once a spin carries Crash off a ledge (such as one he landed on mid-spin), he can't jump until the spin ends. This lets him jump for a moment after leaving the ledge, as he can when walking off one.");
  DrawOnOff("Speed display", &settings.speed_display,
    "Show how fast Crash is moving in the top right corner.");
  DrawOnOff("Spin display", &settings.spin_display,
    "Show how many spins Crash has left in the top right corner.");
  if (!BeginLabelledRows("game_adjustment_fields")) { return; }
  DrawNumberRow(LOADING_SCREEN_TIME_LABEL, &settings.loading_screen_min_ms,
    100, SETTINGS_LOADING_SCREEN_MAX_MS, !settings.skip_loading_screen,
    "Minimum loading screen time: keep the loading screen up for at least this long. 0 shows it only while loading.");
  EndFieldRows();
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

/* the model grid's width, which every tab has */
static float TabWidth(void) {
  return MODEL_COLUMNS * (MODEL_BUTTON_WIDTH + igGetStyle()->ItemSpacing.x);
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
  if (DrawLitButton(model_list[idx].name, current == idx, MODEL_BUTTON_WIDTH))
    StandInParseModel(model_list[idx].value, &popup_edit.model);
}

/* the heading's models, a row of MODEL_COLUMNS at a time */
static void DrawModelGrid(const char *heading) {
  int i, current, column;

  current = ModelListFind(&popup_edit.model);
  column = 0;
  for (i=0;i<model_list_count;i++) {
    if (SDL_strcmp(model_list[i].group, heading) != 0) { continue; }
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

static int GridRows(const char *heading) {
  int i, count;

  for (i=0, count=0;i<model_list_count;i++)
    count += SDL_strcmp(model_list[i].group, heading) == 0;
  return (count + MODEL_COLUMNS - 1) / MODEL_COLUMNS;
}

/* the tallest tab's size: the crash tab (the preset, and the colour picker with its hex box), or the longest grid of
   models with the preview under it */
static ImVec2 TabSize(const char *headings[], int count) {
  float crash, models;
  int i, rows;

  for (i=0, rows=0;i<count;i++) {
    if (!ModelListIsCrashHeading(headings[i])) { rows = SDL_max(rows, GridRows(headings[i])); }
  }
  crash = igGetFrameHeightWithSpacing() * 2 + PickerWidth();
  models = igGetFrameHeightWithSpacing() * rows + PREVIEW_HEIGHT;
  return (ImVec2){ TabWidth(), SDL_max(crash, models) + igGetStyle()->WindowPadding.y };
}

/* the picked model under a tab's models, as soon as they end */
static void DrawModelsTab(const char *repo, const char *heading) {
  DrawModelGrid(heading);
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
  igBeginChild_Str("##tab", size, false, 0);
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
  size = TabSize(headings, count);
  opened_on = popup_just_opened ? ModelListHeadingOf(&popup_edit.model, headings, count) : -1;
  popup_just_opened = 0;
  if (!igBeginTabBar("##models", 0)) { return; }
  for (i=0;i<count;i++)
    DrawModelTab(repo, headings, i, opened_on, size);
  igEndTabBar();
}

static void DrawChosenModel(void) {
  char code[STANDIN_VALUE_MAX];

  igText("Chosen model: %s", ModelListName(&popup_edit.model, code));
  DrawTooltip("What this player looks like. He still plays as Crash, and on the hog levels he's drawn as Crash.");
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
  igOpenPopup_Str(title, 0);
}

static void DrawOutfitSummary(const char *label, int player_idx) {
  char code[STANDIN_VALUE_MAX];
  int clicked;

  if (!StandInIsCrash(&settings.models[player_idx])) {
    igTextUnformatted(ModelListName(&settings.models[player_idx], code), 0);
    return;
  }
  clicked = ClickedOutfitSwatch(&settings.outfits[player_idx]);
  if (clicked != NO_COLOUR) { OpenOutfitPopup(label, player_idx, clicked); }
}

/* whether its popup is open */
static int DrawOutfit(const char *repo, const char *label, int player_idx) {
  int open;

  BeginFieldRow(label, "What this player looks like: Crash in colours of your own, or another model from the game.");
  igPushID_Str(label);
  DrawOutfitSummary(label, player_idx);
  igSameLine(0, -1);
  if (igSmallButton("Edit")) { OpenOutfitPopup(label, player_idx, OUTFIT_COLOUR_FUR); }
  DrawTooltip("Choose this player's model and colours.");
  open = DrawOutfitPopup(repo, label);
  igPopID();
  return open;
}

static void DrawCoopFields(const char *repo) {
  int open;

  DrawGroupTitle("Co-op");
  BeginToggles();
  DrawOnOff("Couch co-op", &settings.two_players,
    "A second Crash plays beside the first, on the Player 2 keyboard keys or a second controller.");
  if (!BeginLabelledRows("coop_fields")) { return; }
  open = DrawOutfit(repo, PLAYER_1_LABEL, 0);
  open = DrawOutfit(repo, PLAYER_2_LABEL, 1) || open;
  EndFieldRows();
  if (!open) { ForgetModelPreview(); } /* read again when a popup next opens: the game's files may be there by then */
}

/* the game's own save and load screens */
static void DrawSavingFields(void) {
  DrawGroupTitle("Saving");
  BeginToggles();
  DrawOnOff("Memory card", &settings.memory_card,
    "Lets the game's own save and load screens save your progress, to files in the memory_card folder.");
}

static void DrawReplayFields(void) {
  DrawGroupTitle("Replays");
  BeginToggles();
  DrawOnOff("Replay inputs", &settings.replay_inputs,
    "Play back the newest recording in build/recorded_inputs/, with the settings it was recorded with");
  if (!BeginLabelledRows("replay_fields")) { return; }
  DrawNumberRow(REPLAY_SPEED_LABEL, &settings.replay_speed, 1, SETTINGS_REPLAY_SPEED_MAX,
    settings.replay_inputs, "How many times normal speed replays play at, or 0 for as fast as possible.");
  EndFieldRows();
}

static void DrawFields(const char *repo) {
  if (BeginLabelledRows("boot_level_fields")) {
    DrawBootLevel(repo);
    EndFieldRows();
  }
  DrawGeneralFields();
  DrawGameAdjustmentFields();
  DrawCoopFields(repo);
  DrawSavingFields();
  DrawReplayFields();
}

static void DrawButtons(const char *repo) {
  if (igButton("Save", (ImVec2){BUTTON_WIDTH, 0})) { SaveSettingsSection(repo); }
  igSameLine(0, -1);
  if (igButton("Reload", (ImVec2){BUTTON_WIDTH, 0})) { LoadSettingsSection(repo); }
  DrawTooltip("Read settings.cfg again, and look for newly built levels.");
  if (!save_status[0]) { return; }
  if (save_failed) { igTextColored(PROBLEM_COLOUR, "%s", save_status); }
  else { igText("%s", save_status); }
}

void DrawSettingsSection(const char *repo) {
  DrawFields(repo);
  igSpacing();
  DrawButtons(repo);
}
