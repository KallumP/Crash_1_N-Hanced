#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "level_delete_section.h"
#include "settings_file.h"
#include "settings_section.h"
#include "ui.h"

#define DELETE_POPUP "Delete level?"
#define DELETE_POPUP_WRAP 420.0f

static struct {
  char name[SETTINGS_BOOT_LEVEL_MAX+1];
  char title[LEVEL_TITLE_MAX + SETTINGS_BOOT_LEVEL_MAX + 4]; /* the popup's name for it */
  int open_popup;
  char problem[LEVEL_TITLE_MAX + SETTINGS_BOOT_LEVEL_MAX + 100]; /* or "" */
} asked;

/* called by its title, and its folder's name if another level has the same title */
void AskToDeleteLevel(const custom_levels *levels, int index) {
  SDL_strlcpy(asked.name, levels->names[index], sizeof(asked.name));
  if (SharesTitle(levels, index)) {
    SDL_snprintf(asked.title, sizeof(asked.title), "%s (%s)", levels->titles[index],
      levels->names[index]);
  } else {
    SDL_strlcpy(asked.title, levels->titles[index], sizeof(asked.title));
  }
  asked.open_popup = 1;
}

void DeleteAskedLevel(const char *repo) {
  asked.problem[0] = 0;
  if (!DeleteCustomLevel(repo, asked.name)) {
    SDL_snprintf(asked.problem, sizeof(asked.problem), "Couldn't delete all of %s: "
      "a file in its folder may be open in another program.", asked.title);
  }
  TakeLevelOffTitleScreen(repo, asked.name);
}

static int DrawDeletePopupButtons(void) {
  int said_yes;

  said_yes = DrawDangerButton("Delete", BUTTON_WIDTH);
  if (said_yes) { igCloseCurrentPopup(); }
  igSameLine(0, -1);
  if (igButton("Cancel", (ImVec2){BUTTON_WIDTH, 0})) { igCloseCurrentPopup(); }
  return said_yes;
}

const char *DrawLevelDeletePopup(void) {
  int said_yes;

  if (asked.open_popup) { igOpenPopup_Str(DELETE_POPUP, 0); }
  asked.open_popup = 0;
  if (!igBeginPopupModal(DELETE_POPUP, 0, ImGuiWindowFlags_AlwaysAutoResize)) { return 0; }
  igText("Delete %s?", asked.title);
  igPushTextWrapPos(DELETE_POPUP_WRAP);
  igTextUnformatted("Its folder in level_src/ and its build are deleted for good.", 0);
  igPopTextWrapPos();
  igSpacing();
  said_yes = DrawDeletePopupButtons();
  igEndPopup();
  return said_yes ? asked.name : 0;
}

void DrawLevelDeleteProblem(void) {
  if (asked.problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", asked.problem); }
}

void ForgetLevelDeleteProblem(void) {
  asked.problem[0] = 0;
}
