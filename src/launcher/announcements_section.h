#ifndef _LAUNCHER_ANNOUNCEMENTS_SECTION_H_
#define _LAUNCHER_ANNOUNCEMENTS_SECTION_H_

/* without the tools or the level server, the News tab says there's no news */
void StartAnnouncementsSection(const char *repo);
void UpdateAnnouncementsSection(void);
/* whether there's news the player hasn't dismissed */
int IsNewsWaiting(void);
void DrawAnnouncementsSection(void);
void StopAnnouncementsSection(void);

#endif /* _LAUNCHER_ANNOUNCEMENTS_SECTION_H_ */
