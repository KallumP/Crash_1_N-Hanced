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

int TextHasLine(const char *text, const char *line) {
  const char *found = strstr(text, line);

  return found && (found == text || found[-1] == '\n') && EndsLine(found[strlen(line)]);
}

int MakefileHasLine(const char *line) {
  char *text = ReadWholeFileOrEmpty("Makefile");
  int has_line = TextHasLine(text, line);

  SDL_free(text);
  return has_line;
}
