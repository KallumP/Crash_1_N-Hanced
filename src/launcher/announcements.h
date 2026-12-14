#ifndef _LAUNCHER_ANNOUNCEMENTS_H_
#define _LAUNCHER_ANNOUNCEMENTS_H_

/*
 * the newest announcements, listed by c1x's tools (tools.h: c1x_tools
 * list-announcements) when the launcher opens
 */
#include <stddef.h>

/* how many the tools list. announcementServer.ts has the same number, and one
   of its tests checks the two are the same */
#define ANNOUNCEMENTS_MAX 5
/* a message's text with its terminating 0: 250 characters, each up to 4 bytes;
   longer is cut short */
#define ANNOUNCEMENT_TEXT_MAX 1004
/* the day one went up, as YYYY-MM-DD, with its terminating 0 */
#define ANNOUNCEMENT_DAY_MAX 11

struct announcements {
  int count;
  int ids[ANNOUNCEMENTS_MAX];
  char days[ANNOUNCEMENTS_MAX][ANNOUNCEMENT_DAY_MAX];
  char messages[ANNOUNCEMENTS_MAX][ANNOUNCEMENT_TEXT_MAX];
};

/* the command listing the newest announcements (run in repo); 0 if the tools'
   path can't be quoted */
int ListAnnouncementsCommand(const char *repo, char *command, size_t size);

/* the announcements in the list's output, which has a line for each:
     announcement: <id>\t<YYYY-MM-DD>\t<message>
   a line not all there yet (the output is read while the list runs) is left out */
void FindAnnouncements(const char *output, announcements *found);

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

#endif /* _LAUNCHER_ANNOUNCEMENTS_H_ */
