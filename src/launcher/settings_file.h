#ifndef _LAUNCHER_SETTINGS_FILE_H_
#define _LAUNCHER_SETTINGS_FILE_H_

#include "pc/settings.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int ReadSettingsFile(const char *path, pc_settings *s);
extern char *SetSettingLine(const char *text, const char *name, const char *value);
extern char *CommentOutSettingLine(const char *text, const char *name);
extern int SaveSettingsFile(const char *path, const char *example_path, const pc_settings *s);
extern int AreSettingsEqual(const pc_settings *a, const pc_settings *b);
extern int SettingsNeedSaving(const pc_settings *now, const pc_settings *saved,
  const pc_settings *last_failed);
extern void ToggleFirstPerson(pc_settings *s);
extern void ToggleThirdPerson(pc_settings *s);
extern void ToggleCouchCoop(pc_settings *s);
extern uint32_t StepSetting(uint32_t value, int step, uint32_t min, uint32_t max);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_SETTINGS_FILE_H_ */
