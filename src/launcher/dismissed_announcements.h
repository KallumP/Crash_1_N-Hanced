#ifndef _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_
#define _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_

#include <stddef.h>
#include "announcements.h"

/* the file in the project's folder keeping which announcements the player has
   dismissed, an id a line */
#define DISMISSED_ANNOUNCEMENTS_FILE "dismissed_announcements.txt"
/* how many ids are read from it; it only keeps those still listed */
#define DISMISSED_MAX 64
/* its text, a listed id a line (9 digits and a line end), with its terminating 0 */
#define DISMISSED_TEXT_MAX (ANNOUNCEMENTS_MAX * 10 + 1)

struct dismissed_announcements {
  int count;
  int ids[DISMISSED_MAX];
};

/* the ids in the dismissed file's text; a line that isn't one is skipped */
void ReadDismissedAnnouncements(const char *text, dismissed_announcements *dismissed);

int IsAnnouncementDismissed(const dismissed_announcements *dismissed, int id);

/* adds id to those dismissed, if it isn't already and there's room */
void DismissAnnouncement(dismissed_announcements *dismissed, int id);

/* the dismissed file's text: the ids dismissed that are listed, an id a line */
void DismissedAnnouncementsText(const dismissed_announcements *dismissed,
  const announcements *listed, char *text, size_t size);

#endif /* _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_ */
