/*
 * listing the newest announcements with c1x's tools (c1x_tools list-announcements)
 */
#include <SDL2/SDL.h>
#include "announcements.h"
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

void ReadDismissedAnnouncements(const char *text, dismissed_announcements *dismissed) {
  dismissed->count = 0;
}

int IsAnnouncementDismissed(const dismissed_announcements *dismissed, int id) {
  return 0;
}

void DismissAnnouncement(dismissed_announcements *dismissed, int id) {
}

void DismissedAnnouncementsText(const dismissed_announcements *dismissed,
  const announcements *listed, char *text, size_t size) {
  text[0] = 0;
}
