/*
 * reading c1x_tools check-level-updates' output
 */
#include <SDL2/SDL.h>
#include "level_updates.h"
#include "tool_output.h"
#include "tools.h"

/* what the tools say before each level's line. levelUpdates.ts has the same
   text, and one of its tests checks the two are the same */
#define LEVEL_UPDATE_PREFIX "level update: "

int CheckLevelUpdatesCommand(const char *repo, char *command, size_t size) {
  return ToolsCommand(repo, "check-level-updates", command, size);
}

/* skips a line that isn't a folder, a tab and nothing but an id */
static void AddUpdateFromLine(const char *line, size_t length, level_updates *updates) {
  size_t name_length, id_length, digits;
  int id, at;

  name_length = FieldLength(line);
  if (line[name_length] != '\t') { return; }
  id_length = length - name_length - 1;
  id = ReadId(line + name_length + 1, &digits);
  if (!id || digits != id_length) { return; }
  at = updates->count;
  if (!CopyWhole(updates->names[at], sizeof(updates->names[at]), line, name_length)) { return; }
  updates->ids[at] = id;
  updates->count++;
}

void FindLevelUpdates(const char *output, level_updates *updates) {
  const char *line;
  size_t length;

  line = output;
  updates->count = 0;
  while (updates->count < CUSTOM_LEVELS_MAX
    && (line = CompleteLineAfter(line, LEVEL_UPDATE_PREFIX, &length))) {
    AddUpdateFromLine(line, length, updates);
  }
}

void ReadUpdateCheck(const char *output, int exit_code, level_updates *updates) {
  if (exit_code == 0) { FindLevelUpdates(output, updates); }
}

int UpdatableModId(const level_updates *updates, const char *name) {
  int i;

  for (i = 0; i < updates->count; i++) {
    if (SDL_strcmp(updates->names[i], name) == 0) { return updates->ids[i]; }
  }
  return 0;
}
