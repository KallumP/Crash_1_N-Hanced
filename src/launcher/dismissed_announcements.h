#ifndef _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_
#define _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_

#include <stddef.h>
#include "tool_output.h"

/* the file in the project's folder keeping which announcements the player has
   dismissed, an id a line */
#define DISMISSED_ANNOUNCEMENTS_FILE "dismissed_announcements.txt"
/* far more than are ever listed, so one taken down for a while is still
   dismissed when it's back */
#define DISMISSED_MAX 64
/* an id and a line end each, and the terminating 0 */
#define DISMISSED_TEXT_MAX (DISMISSED_MAX * (ID_DIGITS_MAX + 1) + 1)

struct dismissed_announcements {
  int count;
  int ids[DISMISSED_MAX];
};

/* the ids in the dismissed file's text; a line that isn't one is skipped */
void ReadDismissedAnnouncements(const char *text, dismissed_announcements *dismissed);

int IsAnnouncementDismissed(const dismissed_announcements *dismissed, int id);

/* when full, the oldest is dropped to make room */
void DismissAnnouncement(dismissed_announcements *dismissed, int id);

/* the dismissed file's text: an id a line, oldest first */
void DismissedAnnouncementsText(const dismissed_announcements *dismissed, char *text,
  size_t size);

#endif /* _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_ */
