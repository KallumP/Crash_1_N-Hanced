#ifndef _LAUNCHER_OLD_RECORDINGS_H_
#define _LAUNCHER_OLD_RECORDINGS_H_

/* makes the recording in the folder at recording_path, if it's from before v1.9, one today's game replays as it was
   played */
extern void ConvertOldRecording(const char *recording_path);
/* every one in recordings_dir, and in the folders in it */
extern void ConvertOldRecordings(const char *recordings_dir);

#endif /* _LAUNCHER_OLD_RECORDINGS_H_ */
