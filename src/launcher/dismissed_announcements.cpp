#include <SDL2/SDL.h>
#include "dismissed_announcements.h"
#include "text_file.h"
#include "tool_output.h"

static int WholeLineId(const char *line, size_t length) {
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
    id = WholeLineId(line, static_cast<size_t>(EndOfLine(line, &next) - line));
    if (id) { DismissAnnouncement(dismissed, id); }
  }
}

/* -1 if it isn't dismissed */
static int PlaceAmongDismissed(const dismissed_announcements *dismissed, int id) {
  int i;

  for (i = 0; i < dismissed->count; i++) {
    if (dismissed->ids[i] == id) { return i; }
  }
  return -1;
}

int IsAnnouncementDismissed(const dismissed_announcements *dismissed, int id) {
  return PlaceAmongDismissed(dismissed, id) >= 0;
}

int CountUndismissedAnnouncements(const announcements *listed,
  const dismissed_announcements *dismissed) {
  int i, count;

  count = 0;
  for (i = 0; i < listed->count; i++) {
    if (!IsAnnouncementDismissed(dismissed, listed->ids[i])) { count++; }
  }
  return count;
}

int CountDismissedAnnouncements(const announcements *listed,
  const dismissed_announcements *dismissed) {
  return listed->count - CountUndismissedAnnouncements(listed, dismissed);
}

static void DropDismissedAt(dismissed_announcements *dismissed, int place) {
  int *dropped;

  dropped = dismissed->ids + place;
  SDL_memmove(dropped, dropped + 1, (dismissed->count - place - 1) * sizeof(int));
  dismissed->count--;
}

void RestoreAnnouncement(dismissed_announcements *dismissed, int id) {
  int place;

  place = PlaceAmongDismissed(dismissed, id);
  if (place >= 0) { DropDismissedAt(dismissed, place); }
}

void DismissAnnouncement(dismissed_announcements *dismissed, int id) {
  if (IsAnnouncementDismissed(dismissed, id)) { return; }
  if (dismissed->count == DISMISSED_MAX) { DropDismissedAt(dismissed, 0); }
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
