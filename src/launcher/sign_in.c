/*
 * signing in to mod.io with c1x's tools (c1x_tools sign-in-email), for a player
 * to download levels while the game isn't live on mod.io
 */
#include <SDL2/SDL.h>
#include "sign_in.h"
#include "tools.h"

/* what the tools say when a level is refused for want of a sign-in.
   levelDownload.ts has the same text, and one of its tests checks the two are the same */
#define SIGN_IN_TO_DOWNLOAD "sign in to mod.io to download this level"
#define SIGN_IN_EMAIL_ARGS "sign-in-email "

int DownloadNeedsSignIn(const char *output) {
  return SDL_strstr(output, SIGN_IN_TO_DOWNLOAD) != 0;
}

int IsEmailCharacter(int c) {
  if (c <= 0 || c > 127) { return 0; } /* isalnum is only defined for a byte */
  return SDL_isalnum(c) || SDL_strchr("._-+@", c) != 0;
}

static int CanSendCodeTo(const char *email) {
  size_t i;

  if (!email[0]) { return 0; }
  for (i = 0; email[i]; i++) {
    if (i + 1 >= SIGN_IN_EMAIL_MAX || !IsEmailCharacter((unsigned char)email[i])) {
      return 0;
    }
  }
  return 1;
}

int SignInEmailCommand(const char *repo, const char *email, char *command,
  size_t size) {
  char args[sizeof(SIGN_IN_EMAIL_ARGS) + SIGN_IN_EMAIL_MAX];

  if (!CanSendCodeTo(email)) { return 0; }
  SDL_snprintf(args, sizeof(args), SIGN_IN_EMAIL_ARGS "%s", email);
  return ToolsCommand(repo, args, command, size);
}
