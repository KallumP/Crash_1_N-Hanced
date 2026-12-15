#ifndef _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_
#define _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_

/*
 * the announcements a player has dismissed, kept in a file of their ids
 */
#include <stddef.h>
#include "announcements.h"
#include "tool_output.h"

/* in the project's folder */
#define DISMISSED_ANNOUNCEMENTS_FILE "dismissed_announcements.txt"
/* 20 lists' worth, so one taken down for a while is still dismissed when it's back */
#define DISMISSED_MAX (ANNOUNCEMENTS_MAX * 20)
/* an id and a line end each, and the terminating 0 */
#define DISMISSED_TEXT_MAX (DISMISSED_MAX * (ID_DIGITS_MAX + 1) + 1)

struct dismissed_announcements {
  int count;
  int ids[DISMISSED_MAX];
};

/* a line that isn't an id is skipped */
void ReadDismissedAnnouncements(const char *text, dismissed_announcements *dismissed);

int IsAnnouncementDismissed(const dismissed_announcements *dismissed, int id);

int CountUndismissedAnnouncements(const announcements *listed,
  const dismissed_announcements *dismissed);

int CountDismissedAnnouncements(const announcements *listed,
  const dismissed_announcements *dismissed);

/* when full, the oldest is dropped to make room */
void DismissAnnouncement(dismissed_announcements *dismissed, int id);

/* no longer dismissed */
void RestoreAnnouncement(dismissed_announcements *dismissed, int id);

/* oldest first */
void DismissedAnnouncementsText(const dismissed_announcements *dismissed, char *text,
  size_t size);

#endif /* _LAUNCHER_DISMISSED_ANNOUNCEMENTS_H_ */
