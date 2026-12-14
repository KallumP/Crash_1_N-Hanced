/*
 * listing the newest announcements with c1x's tools (c1x_tools list-announcements)
 */
#include <SDL2/SDL.h>
#include "announcements.h"
#include "text_file.h"
#include "tool_output.h"
#include "tools.h"

/* what the tools say before each announcement's line. announcements.ts has the
   same text, and one of its tests checks the two are the same */
#define ANNOUNCEMENT "announcement: "

int ListAnnouncementsCommand(const char *repo, char *command, size_t size) {
  return ToolsCommand(repo, "list-announcements", command, size);
}

/* an announcement's line, after its prefix, as the next of found; a line that
   isn't one is skipped */
static void ReadAnnouncementLine(const char *line, announcements *found) {
  size_t id_length, day_length;
  const char *day, *message;
  int id, at;

  id = ReadId(line, &id_length);
  if (!id || line[id_length] != '\t') { return; }
  day = line + id_length + 1;
  day_length = FieldLength(day);
  if (day[day_length] != '\t') { return; }
  message = day + day_length + 1;
  at = found->count;
  if (!CopyWhole(found->days[at], ANNOUNCEMENT_DAY_MAX, day, day_length)) { return; }
  CopyCutShort(found->messages[at], ANNOUNCEMENT_TEXT_MAX, message, LineLength(message));
  found->ids[at] = id;
  found->count++;
}

void FindAnnouncements(const char *output, announcements *found) {
  const char *line;
  size_t length;

  line = output;
  found->count = 0;
  while (found->count < ANNOUNCEMENTS_MAX
    && (line = CompleteLineAfter(line, ANNOUNCEMENT, &length))) {
    ReadAnnouncementLine(line, found);
  }
}

/* the id a line of the dismissed file is (length long); 0 if it isn't one */
static int DismissedIdOf(const char *line, size_t length) {
  size_t digits;
  int id;

  id = ReadId(line, &digits);
  return digits == length ? id : 0;
}

void ReadDismissedAnnouncements(const char *text, dismissed_announcements *dismissed) {
  const char *line, *next;
  int id;

  dismissed->count = 0;
  for (line = text; *line && dismissed->count < DISMISSED_MAX; line = next) {
    id = DismissedIdOf(line, (size_t)(EndOfLine(line, &next) - line));
    if (id) { dismissed->ids[dismissed->count++] = id; }
  }
}

int IsAnnouncementDismissed(const dismissed_announcements *dismissed, int id) {
  int i;

  for (i = 0; i < dismissed->count; i++) {
    if (dismissed->ids[i] == id) { return 1; }
  }
  return 0;
}

void DismissAnnouncement(dismissed_announcements *dismissed, int id) {
  if (IsAnnouncementDismissed(dismissed, id) || dismissed->count >= DISMISSED_MAX) { return; }
  dismissed->ids[dismissed->count++] = id;
}

void DismissedAnnouncementsText(const dismissed_announcements *dismissed,
  const announcements *listed, char *text, size_t size) {
  size_t length;
  int i;

  text[0] = 0;
  length = 0;
  for (i = 0; i < listed->count; i++) {
    if (!IsAnnouncementDismissed(dismissed, listed->ids[i])) { continue; }
    length += SDL_snprintf(text + length, size - length, "%d\n", listed->ids[i]);
    if (length >= size) { return; }
  }
}
