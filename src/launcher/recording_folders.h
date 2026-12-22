#ifndef _LAUNCHER_RECORDING_FOLDERS_H_
#define _LAUNCHER_RECORDING_FOLDERS_H_

/* moves each recording made before recordings were folders, a .inputs file
   with its .settings, .version and .card beside it, into a folder of its own
   named for it (see pc/recording_names.h). it looks in recordings_dir and in
   the folders in it that aren't recordings, such as _valuable */
extern void MoveLooseRecordingsIntoFolders(const char *recordings_dir);

#endif /* _LAUNCHER_RECORDING_FOLDERS_H_ */
