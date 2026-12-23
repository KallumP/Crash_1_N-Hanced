/*
 * paths for the launcher, which lives in the repo's top folder and works
 * on that folder, whatever folder it's started from
 */
#include <sys/stat.h>
#include <stdio.h>
#include <dirent.h>
#include <unistd.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#endif
#include <SDL2/SDL.h>
#include "paths.h"

static int IsSeparator(char c) {
  return c == '/' || c == '\\';
}

/* launcher_folder (the launcher's own, e.g. ".../c1x/") without its trailing separators */
void RepoFolderFromLauncherFolder(const char *launcher_folder, char *repo, size_t size) {
  size_t len;

  SDL_strlcpy(repo, launcher_folder, size);
  len = SDL_strlen(repo);
  while (len > 1 && IsSeparator(repo[len-1])) { len--; }
  repo[len] = 0;
}

/* folder/name, without doubling a separator folder ends with */
void JoinPath(char *path, size_t size, const char *folder, const char *name) {
  size_t len;

  len = SDL_strlen(folder);
  if (len > 0 && IsSeparator(folder[len-1])) {
    SDL_snprintf(path, size, "%s%s", folder, name);
  }
  else {
    SDL_snprintf(path, size, "%s/%s", folder, name);
  }
}

time_t LauncherBuiltTime(const char *repo) {
  char launcher[PATH_MAX_LEN];
  struct stat info;

  JoinPath(launcher, sizeof(launcher), repo, LAUNCHER_FILE_NAME);
  if (stat(launcher, &info) != 0) { return 0; }
  return info.st_mtime;
}

/* the repo folder, from the launcher's own path; returns 0 if it can't tell */
int FindRepoFolder(char *repo, size_t size) {
  char *launcher_folder;

  launcher_folder = SDL_GetBasePath();
  if (!launcher_folder) { return 0; }
  RepoFolderFromLauncherFolder(launcher_folder, repo, size);
  SDL_free(launcher_folder);
  return 1;
}

int IsFileThere(const char *path) {
  SDL_RWops *file;

  file = SDL_RWFromFile(path, "rb");
  if (!file) { return 0; }
  SDL_RWclose(file);
  return 1;
}

int FirstFileThere(const char **paths, int count) {
  int i;

  for (i = 0; i < count; i++) {
    if (IsFileThere(paths[i])) { return i; }
  }
  return -1;
}

/* a link (on Windows, a junction or symlink: a reparse point) is removed itself,
   never what it points to, which may be outside the level's folder */
#ifdef _WIN32
static int IsLink(const char *path) {
  DWORD attributes = GetFileAttributesA(path);

  return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT);
}

static int RemoveLink(const char *path) {
  if (GetFileAttributesA(path) & FILE_ATTRIBUTE_DIRECTORY) { return RemoveDirectoryA(path) != 0; }
  return DeleteFileA(path) != 0;
}
#else
static int IsLink(const char *path) {
  struct stat info;

  return lstat(path, &info) == 0 && S_ISLNK(info.st_mode);
}

static int RemoveLink(const char *path) {
  return remove(path) == 0;
}
#endif

int IsDotEntry(const char *name) {
  return SDL_strcmp(name, ".") == 0 || SDL_strcmp(name, "..") == 0;
}

int IsFolder(const char *path) {
  struct stat info;

  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

void MakeFolder(const char *path) {
#ifdef _WIN32
  _mkdir(path);
#else
  mkdir(path, 0777);
#endif
}

static int RemoveFolderContents(const char *folder) {
  char path[PATH_MAX_LEN];
  struct dirent *entry;
  DIR *dir;
  int removed = 1;

  dir = opendir(folder);
  if (!dir) { return 0; }
  while ((entry = readdir(dir))) {
    if (IsDotEntry(entry->d_name)) { continue; }
    JoinPath(path, sizeof(path), folder, entry->d_name);
    removed = RemoveFileTree(path) && removed; /* in this order, so it tries every file */
  }
  closedir(dir);
  return removed;
}

int RemoveFileTree(const char *path) {
  struct stat info;

  if (IsLink(path)) { return RemoveLink(path); }
  if (stat(path, &info) != 0) { return 1; }
  if (!S_ISDIR(info.st_mode)) { return remove(path) == 0; }
  return RemoveFolderContents(path) && rmdir(path) == 0;
}
