#ifndef _LAUNCHER_ANNOUNCEMENTS_SECTION_H_
#define _LAUNCHER_ANNOUNCEMENTS_SECTION_H_

/* nothing shows without the tools or the level server */
void StartAnnouncementsSection(const char *repo);
void UpdateAnnouncementsSection(void);
/* News, and how many there are while any aren't dismissed */
const char *NewsTabLabel(void);
void DrawAnnouncementsSection(void);
void StopAnnouncementsSection(void);

#endif /* _LAUNCHER_ANNOUNCEMENTS_SECTION_H_ */
