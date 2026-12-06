/*
 * signing in to mod.io with c1x's tools (c1x_tools sign-in-email and
 * sign-in-code), for a player to download levels while the game isn't live on mod.io
 */
#include <SDL2/SDL.h>
#include "sign_in.h"
#include "tools.h"

/* what the tools say when a level is refused for want of a sign-in.
   levelDownload.ts has the same text, and one of its tests checks the two are the same */
#define SIGN_IN_TO_DOWNLOAD "sign in to mod.io to download this level"
#define SIGN_IN_EMAIL_ARGS "sign-in-email "
#define SIGN_IN_CODE_ARGS "sign-in-code "

int DownloadNeedsSignIn(const char *output) {
  return SDL_strstr(output, SIGN_IN_TO_DOWNLOAD) != 0;
}

int IsEmailCharacter(int c) {
  if (c <= 0 || c > 127) { return 0; } /* isalnum is only defined for a byte */
  return SDL_isalnum(c) || SDL_strchr("._-+@", c) != 0;
}

int IsCodeCharacter(int c) {
  if (c <= 0 || c > 127) { return 0; } /* isalnum is only defined for a byte */
  return SDL_isalnum(c);
}

/* whether text has something in it, fits in max with its terminating 0, and has
   only characters is_character allows */
static int CanGoOnCommandLine(const char *text, size_t max, int (*is_character)(int)) {
  size_t i;

  if (!text[0]) { return 0; }
  for (i = 0; text[i]; i++) {
    if (i + 1 >= max || !is_character((unsigned char)text[i])) { return 0; }
  }
  return 1;
}

int SignInEmailCommand(const char *repo, const char *email, char *command,
  size_t size) {
  char args[sizeof(SIGN_IN_EMAIL_ARGS) + SIGN_IN_EMAIL_MAX];

  if (!CanGoOnCommandLine(email, SIGN_IN_EMAIL_MAX, IsEmailCharacter)) { return 0; }
  SDL_snprintf(args, sizeof(args), SIGN_IN_EMAIL_ARGS "%s", email);
  return ToolsCommand(repo, args, command, size);
}

int SignInCodeCommand(const char *repo, const char *code, char *command,
  size_t size) {
  char args[sizeof(SIGN_IN_CODE_ARGS) + SIGN_IN_CODE_MAX];

  if (!CanGoOnCommandLine(code, SIGN_IN_CODE_MAX, IsCodeCharacter)) { return 0; }
  SDL_snprintf(args, sizeof(args), SIGN_IN_CODE_ARGS "%s", code);
  return ToolsCommand(repo, args, command, size);
}
