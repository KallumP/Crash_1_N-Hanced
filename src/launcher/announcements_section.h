#ifndef _LAUNCHER_ANNOUNCEMENTS_SECTION_H_
#define _LAUNCHER_ANNOUNCEMENTS_SECTION_H_

/* the newest announcements the player hasn't dismissed, above the tabs: listed
   by c1x's tools in the background when the launcher opens (c1x_tools
   list-announcements), and nothing without the tools or the level server */
void StartAnnouncementsSection(const char *repo);
void UpdateAnnouncementsSection(void);
void DrawAnnouncementsSection(void);
void StopAnnouncementsSection(void);

#endif /* _LAUNCHER_ANNOUNCEMENTS_SECTION_H_ */
