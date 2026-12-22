#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "test_files.h"

static int IsLine(const char *start, const char *end, const char *line) {
  size_t length = (size_t)(end - start);

  return length == strlen(line) && strncmp(start, line, length) == 0;
}

int TextHasLine(const char *text, const char *line) {
  const char *start, *next;

  for (start = text; *start; start = next) {
    if (IsLine(start, EndOfLine(start, &next), line)) { return 1; }
  }
  return 0;
}
int MakefileHasLine(const char *line) {
  char *text = ReadWholeFileOrEmpty("Makefile");
  int has_line = TextHasLine(text, line);

  SDL_free(text);
  return has_line;
}
