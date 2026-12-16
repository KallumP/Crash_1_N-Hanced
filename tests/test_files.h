#ifndef _TEST_FILES_H_
#define _TEST_FILES_H_

/*
 * file and folder helpers shared by the tests (paths are from the project root).
 * reading and writing whole files uses the launcher's text_file helpers:
 * WriteWholeFile(path, text) and ReadWholeFile(path), whose text is SDL_free'd.
 */
#include "launcher/text_file.h"

#ifdef __cplusplus
extern "C" {
#endif

/* make a folder; fine if it already exists */
extern void MakeFolder(const char *path);

/* whether text has this whole line */
extern int TextHasLine(const char *text, const char *line);

/* whether the project's Makefile has this whole line */
extern int MakefileHasLine(const char *line);

#ifdef __cplusplus
}
#endif

#endif /* _TEST_FILES_H_ */
