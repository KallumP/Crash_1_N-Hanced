#ifndef _LAUNCHER_FILE_DIALOG_H_
#define _LAUNCHER_FILE_DIALOG_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int CanChooseFiles(void);
extern int ChooseDiscImage(char *path, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* _LAUNCHER_FILE_DIALOG_H_ */
