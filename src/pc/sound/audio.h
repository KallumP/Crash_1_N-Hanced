#ifndef _PC_AUDIO_H_
#define _PC_AUDIO_H_

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void SwAudioInit();
extern void SwAudioKill();
extern void SwSetMVol(uint32_t vol);
extern void SwLoadSample(int voice_idx, uint8_t *data, size_t size);
extern void SwUnloadSample(int voice_idx);
extern int SwVoiceHasSample(int voice_idx);
extern void SwNoteOn(int voice_idx);
extern void SwNoteOff(int voice_idx);
extern void SwVoiceSetVolume(int voice_idx, uint32_t voll, uint32_t volr);
extern void SwVoiceSetPitch(int voice_idx, uint32_t pitch);
extern void SwGetAllKeysStatus(uint8_t *status);

typedef void (*svoice_callback_t)(int id, float amp[2], float freq, int len, int16_t *data); 
extern void SwVoiceSetCallback(int voice_idx, svoice_callback_t callback);
extern void SwVoiceSetGain(int voice_idx, float gain);

extern void SwAudioHold();
extern void SwAudioRelease();

#ifdef __cplusplus
}
#endif

#endif /* _PC_AUDIO_H_ */
