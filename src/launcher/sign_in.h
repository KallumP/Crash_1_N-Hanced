#ifndef _LAUNCHER_SIGN_IN_H_
#define _LAUNCHER_SIGN_IN_H_

/*
 * signing in to mod.io from the launcher's Online levels, with c1x's tools
 * (c1x_tools sign-in-email), for a player to download levels while the game
 * isn't live on mod.io
 */
#include <stddef.h>

/* an email's text, with room for its terminating 0 */
#define SIGN_IN_EMAIL_MAX 128
/* a sign-in code's text (mod.io's are 5 characters), with room for its terminating 0 */
#define SIGN_IN_CODE_MAX 16

/* whether c can be in an email: a letter, number or . _ - + @. the email goes on
   the tools' command line as it is, so nothing a shell would read can be */
extern int IsEmailCharacter(int c);

/* whether a download's output says the level was refused for want of a sign-in */
extern int DownloadNeedsSignIn(const char *output);

/* the command having mod.io email a sign-in code to email (run in repo); 0 if
   email is empty, too long, or has a character other than a letter, number or
   . _ - + @ (it goes on the tools' command line as it is), or the tools' path
   can't be quoted */
extern int SignInEmailCommand(const char *repo, const char *email, char *command,
  size_t size);

/* whether c can be in a sign-in code: a letter or number */
extern int IsCodeCharacter(int c);

/* the command signing in to mod.io with the code that was emailed (run in repo),
   saving the sign-in for downloads; 0 if code is empty, too long, or has a
   character other than a letter or number, or the tools' path can't be quoted */
extern int SignInCodeCommand(const char *repo, const char *code, char *command,
  size_t size);

#endif /* _LAUNCHER_SIGN_IN_H_ */
