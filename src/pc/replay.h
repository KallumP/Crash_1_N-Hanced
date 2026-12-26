#ifndef _PC_REPLAY_H_
#define _PC_REPLAY_H_

#include <stdio.h>
#include <time.h>
#include "common.h"
#include "pad.h"
#include "recording_names.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REPLAY_MAGIC 0x33434552 /* "REC3" */

/* state needed to start a level the same way again */
typedef struct {
  uint32_t magic;
  uint32_t lid;         /* level the recording starts in */
  uint32_t seed;        /* random seed at the start */
  int32_t start_ticks;  /* tick count at the start */
} replay_header;

/* which way player one looks in first or third person, in 12 bit angles (see firstperson.h); nothing else reads it */
typedef struct {
  int16_t yaw;
  int16_t pitch;
} replay_look;

/* one frame of input */
typedef struct {
  int32_t ticks;        /* tick count when the frame was drawn */
  uint32_t held[PAD_PLAYER_COUNT]; /* as SwPadRead returns them: pad 1's in the upper 16 bits */
  replay_look look;
} replay_frame;

typedef struct {
  FILE *file;           /* open recording, or 0 */
} replay_recorder;

extern int ReplayRecordStart(replay_recorder *r, const char *path,
  replay_header *header);
extern void ReplayRecordFrame(replay_recorder *r, int32_t ticks,
  const uint32_t held[PAD_PLAYER_COUNT], replay_look look);
extern void ReplayRecordStop(replay_recorder *r);

extern void ReplayFolderName(char *path, size_t size, const char *dir,
  struct tm *start);
extern int ReplayNewestRecording(const char *dir, char *path, size_t size);
/* older recordings the launcher hasn't moved into folders yet */
extern int ReplayHasLooseRecordings(const char *dir);
extern void ReplayInputsFile(char *path, size_t size, const char *recording_path);
extern void ReplayCardDir(char *dir, size_t size, const char *recording_path);
extern void ReplaySettingsFile(char *path, size_t size, const char *recording_path);
extern void ReplayVersionFile(char *path, size_t size, const char *recording_path);
extern int ReplayKeepVersion(const char *recording_path, const char *version);
extern int ReplayRecordedVersion(const char *recording_path, char *version, size_t size);
extern void ReplayVersionLabel(const char *recording_path, char *label, size_t size);
extern int ReplayMakeDir(const char *dir);
/* returns 0 if dir can't be made or is already there */
extern int ReplayMakeNewDir(const char *dir);
extern int ReplayCanPlay(const char *recording_path);

/* game side */
#define REPLAY_RECORD 1
#define REPLAY_PLAY   2

extern int ReplayStart(const char *recording_path, int mode, uint32_t lid,
  uint32_t seed);
extern void ReplayUpdate();
extern int ReplayHeld(int idx, uint32_t *held);
extern void ReplaySetLook(replay_look look);
extern int ReplayLook(replay_look *look);
extern int ReplayIsPlaying();
/* writes the path of the folder it makes to new_path; returns 0 if it can't be made */
typedef int (*replay_make_carry_on_folder)(const char *replayed_path, char *new_path, size_t size);
extern void ReplaySetCarryOnFolder(replay_make_carry_on_folder make_folder);
extern const char *ReplayPlayingVersionLabel();
extern void ReplayStop();

#ifdef __cplusplus
}
#endif

#endif /* _PC_REPLAY_H_ */
