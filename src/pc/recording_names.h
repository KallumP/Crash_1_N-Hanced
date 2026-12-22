#ifndef _PC_RECORDING_NAMES_H_
#define _PC_RECORDING_NAMES_H_

#define REPLAY_DIR "recorded_inputs" /* next to the executable; one folder per run, named by start time */

/* what a recording's folder holds; the game records it and the launcher moves
   older recordings, made as files side by side, into this layout */
#define REPLAY_INPUTS_NAME   "inputs"
#define REPLAY_SETTINGS_NAME "settings.cfg"
#define REPLAY_VERSION_NAME  "version"
#define REPLAY_CARD_NAME     "card"

/* an older recording's inputs, a file beside the others rather than in a folder */
#define REPLAY_LOOSE_INPUTS_EXTENSION ".inputs"

#endif /* _PC_RECORDING_NAMES_H_ */
