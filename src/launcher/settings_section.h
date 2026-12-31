#ifndef _LAUNCHER_SETTINGS_SECTION_H_
#define _LAUNCHER_SETTINGS_SECTION_H_

extern void LoadSettingsSection(const char *repo);
extern int SaveSettingsSection(const char *repo);
extern void UpdateSettingsSection(const char *repo);
extern void DrawSettingsSection(const char *repo);
extern void CloseSettingsSection(const char *repo);

/* list the custom levels again for the boot level dropdown, as after a build */
extern void ListSettingsLevels(const char *repo);

/* if level is the boot level, there's none, in settings.cfg too */
extern void TakeLevelOffTitleScreen(const char *repo, const char *level);

/* make level the boot level, saving settings.cfg, as once it's built */
extern void BootIntoLevel(const char *repo, const char *level);

/* whether Play replays the newest recording */
extern int IsReplayInputsOn(void);

/* the level the Settings tab has put on the title screen, saved or not, or "" for none */
extern const char *TitleScreenLevel(void);

#endif /* _LAUNCHER_SETTINGS_SECTION_H_ */
