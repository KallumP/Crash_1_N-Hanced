#include <string.h>
#include "utest.h"
#include "launcher/sign_in.h"
#include "test_tools_command.h"

UTEST(launcher_sign_in, a_download_refused_for_want_of_a_sign_in_needs_one) {
  ASSERT_TRUE(DownloadNeedsSignIn("sign in to mod.io to download this level\n"));
}

UTEST(launcher_sign_in, a_download_that_failed_otherwise_needs_no_sign_in) {
  const char *output = "couldn't download level 17302: the download answered 500\n";

  ASSERT_FALSE(DownloadNeedsSignIn(output));
}

UTEST(launcher_sign_in, an_email_runs_from_the_tools) {
  const char *email = "crash.b_1+n-x@example.co.uk";
  char command[512];

  ASSERT_TRUE(SignInEmailCommand(REPO, email, command, sizeof(command)));
  ASSERT_STREQ(TOOLS " sign-in-email crash.b_1+n-x@example.co.uk", command);
}

UTEST(launcher_sign_in, an_email_with_other_characters_runs_nothing) {
  const char *email = "crash & calc@example.com";
  char command[512];

  ASSERT_FALSE(SignInEmailCommand(REPO, email, command, sizeof(command)));
}

UTEST(launcher_sign_in, no_email_runs_nothing) {
  char command[512];

  ASSERT_FALSE(SignInEmailCommand(REPO, "", command, sizeof(command)));
}

UTEST(launcher_sign_in, an_email_too_long_to_keep_runs_nothing) {
  char command[512], email[SIGN_IN_EMAIL_MAX + 1];

  memset(email, 'a', SIGN_IN_EMAIL_MAX);
  email[SIGN_IN_EMAIL_MAX] = 0;
  ASSERT_FALSE(SignInEmailCommand(REPO, email, command, sizeof(command)));
}

UTEST(launcher_sign_in, a_code_runs_from_the_tools) {
  char command[512];

  ASSERT_TRUE(SignInCodeCommand(REPO, "A1b2C", command, sizeof(command)));
  ASSERT_STREQ(TOOLS " sign-in-code A1b2C", command);
}

UTEST(launcher_sign_in, a_code_with_other_characters_runs_nothing) {
  char command[512];

  ASSERT_FALSE(SignInCodeCommand(REPO, "12 & 3", command, sizeof(command)));
}

UTEST(launcher_sign_in, no_code_runs_nothing) {
  char command[512];

  ASSERT_FALSE(SignInCodeCommand(REPO, "", command, sizeof(command)));
}

UTEST(launcher_sign_in, a_code_too_long_to_keep_runs_nothing) {
  char command[512], code[SIGN_IN_CODE_MAX + 1];

  memset(code, 'a', SIGN_IN_CODE_MAX);
  code[SIGN_IN_CODE_MAX] = 0;
  ASSERT_FALSE(SignInCodeCommand(REPO, code, command, sizeof(command)));
}
