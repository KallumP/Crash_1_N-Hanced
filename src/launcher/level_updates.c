/*
 * the levels downloaded from mod.io that have a newer file there, as c1x's tools
 * find them (c1x_tools check-level-updates)
 */
#include <SDL2/SDL.h>
#include "level_updates.h"
#include "tool_output.h"
#include "tools.h"

#define ID_DIGITS_MAX 9 /* the most an id has: any more could be too big for an int */
/* what the tools say before each level's line. levelUpdates.ts has the same
   text, and one of its tests checks the two are the same */
#define LEVEL_UPDATE "level update: "

int CheckLevelUpdatesCommand(const char *repo, char *command, size_t size) {
  return ToolsCommand(repo, "check-level-updates", command, size);
}

/* the id that's all of text (length long), or 0 if it isn't one */
static int ReadWholeId(const char *text, size_t length) {
  size_t digits;

  digits = DigitCount(text);
  if (digits == 0 || digits > ID_DIGITS_MAX || digits != length) { return 0; }
  return SDL_atoi(text);
}

/* a level's line (length long), after its prefix, as the next of updates; a
   line that isn't one is skipped */
static void ReadUpdateLine(const char *line, size_t length, level_updates *updates) {
  size_t name_length;
  int id, at;

  name_length = FieldLength(line);
  if (line[name_length] != '\t') { return; }
  id = ReadWholeId(line + name_length + 1, length - name_length - 1);
  at = updates->count;
  if (!id || !CopyWhole(updates->names[at], sizeof(updates->names[at]), line,
    name_length)) { return; }
  updates->ids[at] = id;
  updates->count++;
}

void FindLevelUpdates(const char *output, level_updates *updates) {
  const char *line;
  size_t length;

  line = output;
  updates->count = 0;
  while (updates->count < CUSTOM_LEVELS_MAX
    && (line = CompleteLineAfter(line, LEVEL_UPDATE, &length))) {
    ReadUpdateLine(line, length, updates);
  }
}

int LevelUpdateId(const level_updates *updates, const char *name) {
  int i;

  for (i = 0; i < updates->count; i++) {
    if (SDL_strcmp(updates->names[i], name) == 0) { return updates->ids[i]; }
  }
  return 0;
}
