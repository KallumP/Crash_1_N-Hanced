#ifndef _AUDIO_H_
#define _AUDIO_H_

#include "common.h"
#include "geom.h"
#include "gool.h"
#include "pc/sound/audio.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef union {
  gool_object *o;
  vec v;
  int32_t s32;
  int16_t s16;
  int8_t s8;
  uint32_t u32;
  uint16_t u16;
  uint8_t u8;
} generic;

#define audio_voice_params_FIELDS \
  uint32_t flags; \
  uint32_t unknown; \
  gool_object *obj; \
  int8_t delay_counter; \
  int8_t sustain_counter; \
  int16_t amplitude; \
  uint16_t case7val; \
  int16_t pitch; \
  vec r_trans; \
  vec trans; \
  int16_t tgt_amplitude; \
  int16_t tgt_pitch; \
  int32_t ramp_counter; \
  int32_t ramp_step; \
  int32_t glide_counter; \
  int32_t glide_step;
typedef struct { audio_voice_params_FIELDS } audio_voice_params;

typedef struct {
  int id;
  union {
    EMBED(audio_voice_params);
    audio_voice_params params;
  };
} audio_voice;

extern audio_voice voices[24];
extern audio_voice_params voice_params;

/* the master volume (0 to 0x7F, as SsSetMVol takes it) for a fade volume
   (0 to 0x3FFF) */
static inline uint32_t AudioFadeMVol(uint32_t fade_vol) {
  return fade_vol >> 7;
}

extern int AudioInit();
extern int AudioKill();
extern void AudioSetVoiceMVol(uint32_t vol);
extern int AudioSetReverbAttr(int mode,
  int16_t depth_left, int16_t depth_right, int delay, int feedback);
extern void AudioVoiceFree(gool_object *obj);
extern int AudioVoiceAlloc();
extern int AudioVoiceCreate(gool_object *obj, eid_t *eid, int vol);
extern void AudioControl(int id, int op, generic *arg, gool_object *obj);
extern void AudioUpdate();

#ifdef __cplusplus
}
#endif

#endif /* _AUDIO_H_ */
