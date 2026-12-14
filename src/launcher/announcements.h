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
/* the most characters the level server takes in a message. its migration has
   the same number, and one of announcements.test.ts's tests checks the two are the same */
#define ANNOUNCEMENT_CHARACTERS_MAX 250
/* up to 4 bytes a character, and the terminating 0 */
#define ANNOUNCEMENT_TEXT_MAX (ANNOUNCEMENT_CHARACTERS_MAX * 4 + 1)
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

#endif /* _LAUNCHER_ANNOUNCEMENTS_H_ */
