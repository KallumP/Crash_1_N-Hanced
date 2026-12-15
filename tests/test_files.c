#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#endif
#include "test_files.h"

void MakeFolder(const char *path) {
#ifdef _WIN32
  mkdir(path);
#else
  mkdir(path, 0777);
#endif
}

/* git checks the Makefile out with \r\n line ends on windows */
static int EndsLine(char c) {
  return c == '\n' || c == '\r';
}

int MakefileHasLine(const char *line) {
  char *text = ReadWholeFile("Makefile");
  char *found = text ? strstr(text, line) : 0;
  int whole = found && (found == text || found[-1] == '\n') && EndsLine(found[strlen(line)]);

  SDL_free(text);
  return whole;
}
