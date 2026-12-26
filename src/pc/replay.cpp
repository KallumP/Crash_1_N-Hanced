/*
 * input recording and replay (pc)
 */
#include <string.h>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include "replay.h"
#include "pad.h"
#include "time.h"
#include "release_version.h"

/* start recording to path; returns 0 if the file can't be opened */
int ReplayRecordStart(replay_recorder *r, const char *path,
  replay_header *header) {
  r->file = fopen(path, "wb");
  if (!r->file) { return 0; }
  header->magic = REPLAY_MAGIC;
  fwrite(header, sizeof(replay_header), 1, r->file);
  return 1;
}

/* record one frame */
void ReplayRecordFrame(replay_recorder *r, int32_t ticks,
  const uint32_t held[PAD_PLAYER_COUNT], replay_look look) {
  replay_frame frame;

  if (!r->file) { return; }
  frame.ticks = ticks;
  memcpy(frame.held, held, sizeof(frame.held));
  frame.look = look;
  fwrite(&frame, sizeof(replay_frame), 1, r->file);
}

/* finish the recording */
void ReplayRecordStop(replay_recorder *r) {
  if (!r->file) { return; }
  fclose(r->file);
  r->file = 0;
}

/* name a recording's folder by its start time, so names sort oldest to newest */
void ReplayFolderName(char *path, size_t size, const char *dir,
  struct tm *start) {
  char stamp[32];

  strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", start);
  snprintf(path, size, "%s/%s", dir, stamp);
}

static void ReplayPathInFolder(char *path, size_t size, const char *folder,
  const char *name) {
  snprintf(path, size, "%s/%s", folder, name);
}

void ReplayInputsFile(char *path, size_t size, const char *recording_path) {
  ReplayPathInFolder(path, size, recording_path, REPLAY_INPUTS_NAME);
}

void ReplayCardDir(char *dir, size_t size, const char *recording_path) {
  ReplayPathInFolder(dir, size, recording_path, REPLAY_CARD_NAME);
}

void ReplaySettingsFile(char *path, size_t size, const char *recording_path) {
  ReplayPathInFolder(path, size, recording_path, REPLAY_SETTINGS_NAME);
}

void ReplayVersionFile(char *path, size_t size, const char *recording_path) {
  ReplayPathInFolder(path, size, recording_path, REPLAY_VERSION_NAME);
}

static const char *KeptVersionText(const char *version) {
  if (!version[0]) { return DEV_BUILD_VERSION; }
  return version;
}

/* dev builds before DEV_BUILD_VERSION was kept left the version file empty */
static int IsDevBuildVersion(const char *version) {
  return !version[0] || strcmp(version, DEV_BUILD_VERSION) == 0;
}

/* the version file holds the version's text alone */
int ReplayKeepVersion(const char *recording_path, const char *version) {
  char path[1024];
  FILE *file;

  ReplayVersionFile(path, sizeof(path), recording_path);
  file = fopen(path, "wb");
  if (!file) { return 0; }
  fputs(KeptVersionText(version), file);
  fclose(file);
  return 1;
}

/* 0 for a recording kept without a version, as every one before 1.9 was */
int ReplayRecordedVersion(const char *recording_path, char *version, size_t size) {
  char path[1024];
  FILE *file;
  size_t len;

  ReplayVersionFile(path, sizeof(path), recording_path);
  file = fopen(path, "rb");
  if (!file) { return 0; }
  len = fread(version, 1, size - 1, file);
  version[len] = 0;
  fclose(file);
  return 1;
}

void ReplayVersionLabel(const char *recording_path, char *label, size_t size) {
  char version[32];

  if (!ReplayRecordedVersion(recording_path, version, sizeof(version))) {
    snprintf(label, size, "recorded before v1.9");
    return;
  }
  if (IsDevBuildVersion(version)) {
    snprintf(label, size, "recorded on a dev build");
    return;
  }
  snprintf(label, size, "recorded on v%s", version);
}

/* other folders, such as one of kept runs, sit beside the recordings */
static int IsRecordingFolder(const char *dir, const char *name) {
  char recording_path[1024], inputs_path[1024];
  struct stat st;

  ReplayPathInFolder(recording_path, sizeof(recording_path), dir, name);
  ReplayInputsFile(inputs_path, sizeof(inputs_path), recording_path);
  return stat(inputs_path, &st) == 0 && S_ISREG(st.st_mode);
}

/* find the newest recording in dir; returns 0 if there are none */
int ReplayNewestRecording(const char *dir, char *path, size_t size) {
  DIR *d;
  struct dirent *e;
  char newest[256];

  d = opendir(dir);
  if (!d) { return 0; }
  newest[0] = 0;
  while ((e = readdir(d))) {
    if (strlen(e->d_name) >= sizeof(newest)) { continue; }
    if (strcmp(e->d_name, newest) <= 0) { continue; }
    if (IsRecordingFolder(dir, e->d_name))
      strcpy(newest, e->d_name);
  }
  closedir(d);
  if (!newest[0]) { return 0; }
  ReplayPathInFolder(path, size, dir, newest);
  return 1;
}

static int IsLooseInputsFile(const char *file_name) {
  size_t len, extension_len;

  len = strlen(file_name);
  extension_len = strlen(REPLAY_LOOSE_INPUTS_EXTENSION);
  if (len <= extension_len) { return 0; }
  return strcmp(&file_name[len - extension_len], REPLAY_LOOSE_INPUTS_EXTENSION) == 0;
}

int ReplayHasLooseRecordings(const char *dir) {
  DIR *d;
  struct dirent *e;
  int found;

  d = opendir(dir);
  if (!d) { return 0; }
  found = 0;
  while (!found && (e = readdir(d)))
    found = IsLooseInputsFile(e->d_name);
  closedir(d);
  return found;
}

int ReplayMakeNewDir(const char *dir) {
#ifdef _WIN32
  return mkdir(dir) == 0;
#else
  return mkdir(dir, 0755) == 0;
#endif
}

/* make dir if it doesn't exist; returns 0 if it can't be made */
int ReplayMakeDir(const char *dir) {
  struct stat st;

  ReplayMakeNewDir(dir);
  return stat(dir, &st) == 0 && S_ISDIR(st.st_mode);
}

/* the recording's inputs, past the header; 0 if it isn't a recording in this format */
static FILE *ReplayOpen(const char *recording_path, replay_header *header) {
  char path[1024];
  FILE *file;

  ReplayInputsFile(path, sizeof(path), recording_path);
  file = fopen(path, "rb");
  if (!file) { return 0; }
  if (fread(header, sizeof(*header), 1, file) != 1 || header->magic != REPLAY_MAGIC) {
    fclose(file);
    return 0;
  }
  return file;
}

int ReplayCanPlay(const char *recording_path) {
  replay_header header;
  FILE *file;

  file = ReplayOpen(recording_path, &header);
  if (!file) { return 0; }
  fclose(file);
  return 1;
}

static replay_recorder recorder = { 0 };

static FILE *replay_file = 0;   /* recording being replayed, or 0 */
static uint32_t replay_held[PAD_PLAYER_COUNT] = { 0 };
static replay_look replayed_look = { 0 };
static replay_look look_to_record = { 0 };
static int replay_desynced = 0;
static char replay_version_label[64] = "";
static char replayed_path[1024] = "";
static replay_make_folder make_carry_on_folder = 0;
static replay_header replayed_header;
static std::vector<replay_frame> run_so_far; /* a replay's frames and those played since, until they're recorded */
static int waiting_to_carry_on = 0;

static void ForgetRunSoFar() {
  waiting_to_carry_on = 0;
  run_so_far.clear();
}

/*
 * start replaying the recording at recording_path. it must have been made with the
 * same boot level and random seed, or it would play out differently
 */
static int ReplayStartPlaying(const char *recording_path, uint32_t lid, uint32_t seed) {
  replay_header header;
  FILE *file;

  file = ReplayOpen(recording_path, &header);
  if (!file) {
    fprintf(stderr, "%s is not an input recording\n", recording_path);
    return 0;
  }
  if (header.lid != lid || header.seed != seed) {
    fprintf(stderr, "%s was recorded with a different boot level or seed\n", recording_path);
    fclose(file);
    return 0;
  }
  replay_file = file;
  replayed_header = header;
  ForgetRunSoFar();
  snprintf(replayed_path, sizeof(replayed_path), "%s", recording_path);
  memset(replay_held, 0, sizeof(replay_held));
  replay_desynced = 0;
  ReplayVersionLabel(recording_path, replay_version_label, sizeof(replay_version_label));
  TimeSetFixed(1);
  SetTicksElapsed(header.start_ticks);
  return 1;
}

static int ReplayStartRecording(const char *recording_path, uint32_t lid, uint32_t seed) {
  replay_header header;
  char inputs_path[1024];

  ReplayInputsFile(inputs_path, sizeof(inputs_path), recording_path);
  TimeSetFixed(1); /* first, so the start time is the one the clock stays at */
  header.lid = lid;
  header.seed = seed;
  header.start_ticks = GetTicksElapsed();
  if (!ReplayRecordStart(&recorder, inputs_path, &header)) {
    TimeSetFixed(0);
    return 0;
  }
  return 1;
}

/*
 * start recording inputs to the recording folder at recording_path (REPLAY_RECORD) or
 * replaying them from it (REPLAY_PLAY), on the fixed clock so that every read
 * of game time is the same on replay. returns 0 if the recording can't be used
 */
int ReplayStart(const char *recording_path, int mode, uint32_t lid, uint32_t seed) {
  if (mode == REPLAY_PLAY)
    return ReplayStartPlaying(recording_path, lid, seed);
  return ReplayStartRecording(recording_path, lid, seed);
}

/* returns 0 if any of it couldn't be written */
static int WriteRunSoFar() {
  size_t count;

  count = run_so_far.size();
  return fwrite(run_so_far.data(), sizeof(replay_frame), count, recorder.file) == count
    && fflush(recorder.file) == 0;
}

static int RecordRunSoFar() {
  char recording_path[1024], inputs_path[1024];

  if (!make_carry_on_folder(replayed_path, recording_path, sizeof(recording_path))) { return 0; }
  ReplayInputsFile(inputs_path, sizeof(inputs_path), recording_path);
  if (!ReplayRecordStart(&recorder, inputs_path, &replayed_header)) { return 0; }
  if (!WriteRunSoFar()) {
    ReplayRecordStop(&recorder);
    remove(inputs_path); /* else it's the newest recording, cut short */
    return 0;
  }
  fprintf(stderr, "recording the rest of the run in %s\n", recording_path);
  return 1;
}

static void CarryOnRecording() {
  if (!RecordRunSoFar()) {
    fprintf(stderr, "could not record the rest of the run\n");
    TimeSetFixed(0);
  }
  ForgetRunSoFar();
}

static void StopPlaying() {
  if (replay_file) {
    fclose(replay_file);
    replay_file = 0;
  }
  TimeSetSpeed(1);
}

/* a run that may be carried on keeps the fixed clock, as every recording is made on it */
static void FinishReplay() {
  fprintf(stderr, "replay finished, back to the keyboard\n");
  StopPlaying();
  waiting_to_carry_on = make_carry_on_folder != 0;
  if (!waiting_to_carry_on) { TimeSetFixed(0); }
}

/* returns 0 at the end of the recording */
static int PlayNextFrame() {
  replay_frame frame;

  if (fread(&frame, sizeof(frame), 1, replay_file) != 1) { return 0; }
  if (frame.ticks != GetTicksElapsed() && !replay_desynced) {
    fprintf(stderr, "replay out of step at tick %d (recorded at %d)\n",
      GetTicksElapsed(), frame.ticks);
    replay_desynced = 1;
  }
  memcpy(replay_held, frame.held, sizeof(replay_held));
  replayed_look = frame.look;
  look_to_record = frame.look; /* the player's look carries on from it when the replay ends */
  frame.ticks = GetTicksElapsed(); /* out of step or not, it's when this run played it */
  run_so_far.push_back(frame);
  return 1;
}

static replay_frame PlayedFrame() {
  replay_frame frame;
  int i;

  frame.ticks = GetTicksElapsed();
  for (i=0;i<PAD_PLAYER_COUNT;i++)
    frame.held[i] = SwPadRead(i);
  frame.look = look_to_record;
  return frame;
}

static int IsAnyButtonHeld(const replay_frame *frame) {
  int i;

  for (i=0;i<PAD_PLAYER_COUNT;i++) {
    if (frame->held[i]) { return 1; }
  }
  return 0;
}

/* a replay only watched to its end leaves no recording, so the one it played stays the newest */
static void KeepUntilCarriedOn(const replay_frame *frame) {
  run_so_far.push_back(*frame);
  if (IsAnyButtonHeld(frame)) { CarryOnRecording(); }
}

static void RecordPlayedFrame() {
  replay_frame frame;

  if (!recorder.file && !waiting_to_carry_on) { return; }
  frame = PlayedFrame();
  if (waiting_to_carry_on) {
    KeepUntilCarriedOn(&frame);
    return;
  }
  ReplayRecordFrame(&recorder, frame.ticks, frame.held, frame.look);
  fflush(recorder.file); /* keep what's recorded if the game crashes */
}

/*
 * record this frame, or read the next frame of the replay; call once per
 * frame, after input is polled. the frame a replay ends on is the player's,
 * so it's recorded
 */
void ReplayUpdate() {
  if (replay_file) {
    if (PlayNextFrame()) { return; }
    FinishReplay();
  }
  RecordPlayedFrame();
}

/* 0 when not replaying, or for a pad no recording has */
int ReplayHeld(int idx, uint32_t *held) {
  if (!replay_file || idx < 0 || idx >= PAD_PLAYER_COUNT) { return 0; }
  *held = replay_held[idx];
  return 1;
}

/* the look the next update records, with the buttons */
void ReplaySetLook(replay_look look) {
  look_to_record = look;
}

/* the look the replay's last update read; 0 when not replaying */
int ReplayLook(replay_look *look) {
  if (!replay_file) { return 0; }
  *look = replayed_look;
  return 1;
}

/* is a recording being replayed (as opposed to recorded, or finished)? */
int ReplayIsPlaying() {
  return replay_file != 0;
}

/* read once when the replay starts, as the corner label shows it every frame */
const char *ReplayPlayingVersionLabel() {
  return replay_version_label;
}

void ReplayCarryOnIn(replay_make_folder make_folder) {
  make_carry_on_folder = make_folder;
}

void ReplayStop() {
  ReplayRecordStop(&recorder);
  ForgetRunSoFar();
  StopPlaying();
  TimeSetFixed(0);
}
