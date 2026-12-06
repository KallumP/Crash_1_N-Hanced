/*
 * the Online levels' sign-in to mod.io, shown when a download was refused for
 * want of one: an email box and a Send code button, which has mod.io email the
 * player a code (c1x_tools sign-in-email, in the background)
 */
#include <SDL2/SDL.h>
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "sign_in_section.h"
#include "command.h"
#include "paths.h"
#include "sign_in.h"
#include "ui.h"

#define EMAIL_WIDTH 260.0f
#define COMMAND_MAX (PATH_MAX_LEN + SIGN_IN_EMAIL_MAX + 64)

static background_command code_email; /* c1x_tools sign-in-email */
static char email[SIGN_IN_EMAIL_MAX]; /* what's typed in the email box */
static char problem[COMMAND_MAX + 32]; /* why the email couldn't be sent, or "" */

static void StartCodeEmail(const char *repo) {
  char command[COMMAND_MAX];
  int has_command;

  has_command = SignInEmailCommand(repo, email, command, sizeof(command));
  StartToolsCommand(&code_email, repo, has_command, command, problem, sizeof(problem));
}

void UpdateSignInSection(void) {
  UpdateBackgroundCommand(&code_email);
}

void StopSignInSection(void) {
  StopBackgroundCommand(&code_email);
}

/* imgui drops a typed character when this returns nonzero */
static int FilterEmailCharacter(ImGuiInputTextCallbackData *data) {
  return !IsEmailCharacter(data->EventChar);
}

static void DrawEmailBox(const char *repo) {
  ImGuiInputTextFlags flags;
  int entered;

  igBeginDisabled(IsBackgroundCommandRunning(&code_email));
  flags = ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_EnterReturnsTrue;
  igSetNextItemWidth(EMAIL_WIDTH);
  entered = igInputTextWithHint("##sign_in_email", "Email", email, sizeof(email), flags,
    FilterEmailCharacter, 0);
  igSameLine(0, -1);
  igBeginDisabled(!email[0]);
  if ((igButton("Send code", (ImVec2){0, 0}) || entered) && email[0]) {
    StartCodeEmail(repo);
  }
  DrawTooltip("mod.io emails you a code to sign in with.");
  igEndDisabled();
  igEndDisabled();
}

void DrawSignInSection(const char *repo) {
  igTextWrapped("Sign in to mod.io to download levels: enter your email, "
    "and mod.io sends you a code.");
  DrawEmailBox(repo);
  if (problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", problem); }
  DrawCommandOutput("sign_in_output", &code_email);
}
