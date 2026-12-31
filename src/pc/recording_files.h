#ifndef _PC_RECORDING_FILES_H_
#define _PC_RECORDING_FILES_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int ReplayNewestRecording(const char *dir, char *path, size_t size);
extern void ReplayInputsFile(char *path, size_t size, const char *recording_path);
extern void ReplayCardDir(char *dir, size_t size, const char *recording_path);
extern void ReplaySettingsFile(char *path, size_t size, const char *recording_path);
extern void ReplayVersionFile(char *path, size_t size, const char *recording_path);

#ifdef __cplusplus
}
#endif

#endif /* _PC_RECORDING_FILES_H_ */
