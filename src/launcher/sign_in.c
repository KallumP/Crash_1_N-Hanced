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
  return IsAsciiAlnum(c) || (c > 0 && SDL_strchr("._-+@", c) != 0);
}

int IsCodeCharacter(int c) {
  return IsAsciiAlnum(c);
}

int SignInEmailCommand(const char *repo, const char *email, char *command,
  size_t size) {
  char args[sizeof(SIGN_IN_EMAIL_ARGS) + SIGN_IN_EMAIL_MAX];

  if (!email[0] || !IsToolsArgument(email, SIGN_IN_EMAIL_MAX, IsEmailCharacter)) {
    return 0;
  }
  SDL_snprintf(args, sizeof(args), SIGN_IN_EMAIL_ARGS "%s", email);
  return ToolsCommand(repo, args, command, size);
}

int SignInCodeCommand(const char *repo, const char *code, char *command,
  size_t size) {
  char args[sizeof(SIGN_IN_CODE_ARGS) + SIGN_IN_CODE_MAX];

  if (!code[0] || !IsToolsArgument(code, SIGN_IN_CODE_MAX, IsCodeCharacter)) { return 0; }
  SDL_snprintf(args, sizeof(args), SIGN_IN_CODE_ARGS "%s", code);
  return ToolsCommand(repo, args, command, size);
}
