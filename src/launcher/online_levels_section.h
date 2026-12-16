#ifndef _LAUNCHER_ONLINE_LEVELS_SECTION_H_
#define _LAUNCHER_ONLINE_LEVELS_SECTION_H_

#ifdef __cplusplus
extern "C" {
#endif

/* the levels tab's levels shared online, each to download into level_src/ */
extern void UpdateOnlineLevelsSection(void);
extern void DrawOnlineLevelsSection(const char *repo);
extern void StopOnlineLevelsSection(void);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_ONLINE_LEVELS_SECTION_H_ */
