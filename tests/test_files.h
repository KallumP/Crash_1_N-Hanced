#ifndef _TEST_FILES_H_
#define _TEST_FILES_H_

/*
 * file and folder helpers shared by the tests (paths are from the project root).
 * reading and writing whole files uses the launcher's text_file helpers:
 * WriteWholeFile(path, text) and ReadWholeFile(path), whose text is SDL_free'd.
 */
#include "launcher/text_file.h"
#include "launcher/paths.h" /* MakeFolder */

/* whether text has this whole line */
extern int TextHasLine(const char *text, const char *line);

/* whether the project's Makefile has this whole line */
extern int MakefileHasLine(const char *line);

#endif /* _TEST_FILES_H_ */
