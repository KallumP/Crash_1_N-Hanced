/*
 * the Online levels' sign-in to mod.io, shown when a download was refused for
 * want of one: an email box and a Send code button, which has mod.io email the
 * player a code, then a code box and a Sign in button, which signs in with it
 * (c1x_tools sign-in-email and sign-in-code, in the background)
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
#define CODE_WIDTH 120.0f
#define COMMAND_MAX (PATH_MAX_LEN + SIGN_IN_EMAIL_MAX + 64)

static background_command code_email;   /* c1x_tools sign-in-email */
static background_command code_sign_in; /* c1x_tools sign-in-code */
static char email[SIGN_IN_EMAIL_MAX]; /* what's typed in the email box */
static char code[SIGN_IN_CODE_MAX];   /* what's typed in the code box */
static char problem[COMMAND_MAX + 32]; /* why a command couldn't start, or "" */

static int IsSigningIn(void) {
  return IsBackgroundCommandRunning(&code_email)
    || IsBackgroundCommandRunning(&code_sign_in);
}

static int WasCodeEmailed(void) {
  return code_email.output[0] && !IsBackgroundCommandRunning(&code_email)
    && code_email.exit_code == 0;
}

static void StartCodeEmail(const char *repo) {
  char command[COMMAND_MAX];
  int has_command;

  has_command = SignInEmailCommand(repo, email, command, sizeof(command));
  StartToolsCommand(&code_email, repo, has_command, command, problem, sizeof(problem));
}

static void StartCodeSignIn(const char *repo) {
  char command[COMMAND_MAX];
  int has_command;

  has_command = SignInCodeCommand(repo, code, command, sizeof(command));
  StartToolsCommand(&code_sign_in, repo, has_command, command, problem, sizeof(problem));
}

/* starts over, for the next time a download needs a sign-in */
static void ClearSignIn(void) {
  code_email.output[0] = 0;
  code_sign_in.output[0] = 0;
  code[0] = 0;
}

int UpdateSignInSection(void) {
  UpdateBackgroundCommand(&code_email);
  if (!UpdateBackgroundCommand(&code_sign_in) || code_sign_in.exit_code != 0) {
    return 0;
  }
  ClearSignIn();
  return 1;
}

void StopSignInSection(void) {
  StopBackgroundCommand(&code_email);
  StopBackgroundCommand(&code_sign_in);
}

/* imgui drops a typed character when this returns nonzero */
static int FilterEmailCharacter(ImGuiInputTextCallbackData *data) {
  return !IsEmailCharacter(data->EventChar);
}

static void DrawEmailBox(const char *repo) {
  ImGuiInputTextFlags flags;
  int entered;

  igBeginDisabled(IsSigningIn());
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

static int FilterCodeCharacter(ImGuiInputTextCallbackData *data) {
  return !IsCodeCharacter(data->EventChar);
}

static void DrawCodeBox(const char *repo) {
  ImGuiInputTextFlags flags;
  int entered;

  igBeginDisabled(IsSigningIn());
  flags = ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_EnterReturnsTrue;
  igSetNextItemWidth(CODE_WIDTH);
  entered = igInputTextWithHint("##sign_in_code", "Code", code, sizeof(code), flags,
    FilterCodeCharacter, 0);
  igSameLine(0, -1);
  igBeginDisabled(!code[0]);
  if ((igButton("Sign in", (ImVec2){0, 0}) || entered) && code[0]) {
    StartCodeSignIn(repo);
  }
  DrawTooltip("Sign in with the code mod.io emailed you, then download the level.");
  igEndDisabled();
  igEndDisabled();
}

void DrawSignInSection(const char *repo) {
  igTextWrapped("Before you can download levels, you need to sign in to mod.io. "
    "It's quick and easy, all you need to do is enter your email, "
    "and you will receive a sign in code from them.");
  DrawEmailBox(repo);
  if (WasCodeEmailed()) { DrawCodeBox(repo); }
  if (problem[0]) { igTextColored(PROBLEM_COLOUR, "%s", problem); }
  DrawCommandOutput("sign_in_output", &code_email);
  DrawCommandOutput("sign_in_code_output", &code_sign_in);
}
