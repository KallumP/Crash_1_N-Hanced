#ifndef _PC_SLIDE_FILES_H_
#define _PC_SLIDE_FILES_H_

#include <stddef.h>

/* crash 2's level file the slide is read from, in folder's streams/ */
extern void SlideFilePath(const char *folder, char *path, size_t size);
extern int SlideIsExtracted(const char *folder);
/* notes in a recording's settings file whether crash could slide in it, which its own slide line may not say */
extern int SlideKeepWithRecording(const char *settings_path, int could_slide);
/* whether crash could slide in a recording, but can't in its replay as the file isn't in folder's streams/ */
extern int SlideReplayNeedsFile(const char *recording_path, const char *folder);

#endif /* _PC_SLIDE_FILES_H_ */
