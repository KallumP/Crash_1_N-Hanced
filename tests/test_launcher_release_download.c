#include <string.h>
#include "utest.h"
#include "launcher/release_download.h"
#include "launcher/paths.h"
#include "test_tools_command.h"
#include "test_files.h"

#define NEW_FOLDER "build/test_launcher_release_download"

UTEST(launcher_release_download, runs_from_the_tools_with_the_version) {
  char command[512];

  ASSERT_TRUE(DownloadReleaseCommand(REPO, "1.5", command, sizeof(command)));
  ASSERT_STREQ(TOOLS " download-release 1.5", command);
}

UTEST(launcher_release_download, isnt_run_for_what_isnt_a_version) {
  char command[512];

  ASSERT_FALSE(DownloadReleaseCommand(REPO, "1.5 & calc", command, sizeof(command)));
}

UTEST(launcher_release_download, finds_the_new_versions_folder) {
  char folder[256];

  ASSERT_TRUE(FindInstalledRelease("installed release: C:\\Games\\c1x-1.5\r\n",
    folder, sizeof(folder)));
  ASSERT_STREQ("C:\\Games\\c1x-1.5", folder);
}

UTEST(launcher_release_download, finds_nothing_before_it_says_where) {
  char folder[256];

  const char *output;

  output = "couldn't download c1x 1.5: the download answered 404\n";
  ASSERT_FALSE(FindInstalledRelease(output, folder, sizeof(folder)));
}

UTEST(launcher_release_download, finds_nothing_while_the_line_isnt_all_there) {
  char folder[256];
  const char *output;

  output = "installed release: C:\\Gam";
  ASSERT_FALSE(FindInstalledRelease(output, folder, sizeof(folder)));
}

UTEST(launcher_release_download, the_new_launcher_is_found_under_this_launchers_name_when_neither_is_there) {
  char path[256];

  InstalledLauncherPath("C:/Games/c1x-1.5", path, sizeof(path));
#ifdef _WIN32
  ASSERT_STREQ("C:/Games/c1x-1.5/c1x_launcher.exe", path);
#else
  ASSERT_STREQ("C:/Games/c1x-1.5/c1x_launcher", path);
#endif
}

/* a new version's folder holding a launcher under each of these names */
static void NewFolderWith(const char *name, const char *other_name) {
  char path[256];

  MakeFolder(NEW_FOLDER);
  JoinPath(path, sizeof(path), NEW_FOLDER, LAUNCHER_FILE_NAME);
  remove(path);
  JoinPath(path, sizeof(path), NEW_FOLDER, LAUNCHER_NEXT_FILE_NAME);
  remove(path);
  JoinPath(path, sizeof(path), NEW_FOLDER, name);
  WriteWholeFile(path, "launcher");
  if (!other_name) { return; }
  JoinPath(path, sizeof(path), NEW_FOLDER, other_name);
  WriteWholeFile(path, "launcher");
}

UTEST(launcher_release_download, the_new_launcher_is_found_under_its_later_name) {
  char path[256];

  NewFolderWith(LAUNCHER_NEXT_FILE_NAME, 0);
  InstalledLauncherPath(NEW_FOLDER, path, sizeof(path));
  ASSERT_STREQ(NEW_FOLDER "/" LAUNCHER_NEXT_FILE_NAME, path);
}

UTEST(launcher_release_download, the_new_launcher_is_found_under_this_launchers_name) {
  char path[256];

  NewFolderWith(LAUNCHER_FILE_NAME, 0);
  InstalledLauncherPath(NEW_FOLDER, path, sizeof(path));
  ASSERT_STREQ(NEW_FOLDER "/" LAUNCHER_FILE_NAME, path);
}

UTEST(launcher_release_download, the_new_launcher_is_found_under_its_later_name_when_both_are_there) {
  char path[256];

  NewFolderWith(LAUNCHER_FILE_NAME, LAUNCHER_NEXT_FILE_NAME);
  InstalledLauncherPath(NEW_FOLDER, path, sizeof(path));
  ASSERT_STREQ(NEW_FOLDER "/" LAUNCHER_NEXT_FILE_NAME, path);
}

UTEST(launcher_release_download, finds_nothing_when_the_folder_is_too_long_to_keep) {
  char folder[8];

  ASSERT_FALSE(FindInstalledRelease("installed release: C:\\Games\\c1x-1.5\n",
    folder, sizeof(folder)));
}
