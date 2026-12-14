/*
 * the announcements a player has dismissed, kept in a file of their ids
 */
#include <SDL2/SDL.h>
#include "dismissed_announcements.h"
#include "text_file.h"
#include "tool_output.h"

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
  for (line = text; *line; line = next) {
    id = DismissedIdOf(line, (size_t)(EndOfLine(line, &next) - line));
    if (id) { DismissAnnouncement(dismissed, id); }
  }
}

int IsAnnouncementDismissed(const dismissed_announcements *dismissed, int id) {
  int i;

  for (i = 0; i < dismissed->count; i++) {
    if (dismissed->ids[i] == id) { return 1; }
  }
  return 0;
}

static void DropOldest(dismissed_announcements *dismissed) {
  SDL_memmove(dismissed->ids, dismissed->ids + 1, (dismissed->count - 1) * sizeof(int));
  dismissed->count--;
}

void DismissAnnouncement(dismissed_announcements *dismissed, int id) {
  if (IsAnnouncementDismissed(dismissed, id)) { return; }
  if (dismissed->count == DISMISSED_MAX) { DropOldest(dismissed); }
  dismissed->ids[dismissed->count++] = id;
}

void DismissedAnnouncementsText(const dismissed_announcements *dismissed, char *text,
  size_t size) {
  size_t length;
  int i;

  text[0] = 0;
  length = 0;
  for (i = 0; i < dismissed->count && length < size; i++) {
    length += SDL_snprintf(text + length, size - length, "%d\n", dismissed->ids[i]);
  }
}
