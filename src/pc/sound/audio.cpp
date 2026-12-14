#include "audio.h"
#include "util.h"
#include "mix.h"
#include "pc/settings.h"

#include <SDL2/SDL.h>
#include <math.h>

#define SVOICE_VOL_BASE 0x3FFF
#define SVOICE_PITCH_BASE 0x1000

typedef struct {
  int len;
  int loop_idx; /* negative index relative to sample end */
  int16_t data[];
} sample_t;

typedef struct {
  int done;
  double t;
  double amp[2];
  double freq;
  sample_t *sample;
} sampler_t;

typedef struct {
  int on;
  int16_t vol[2];
  int pitch;
  sampler_t sampler;
  svoice_callback_t callback;
  float gain;
} svoice_t;

const sampler_t def_sampler = { 
  .amp = { 1.0, 1.0 } 
};
const svoice_t def_svoice = {  
  .vol = { SVOICE_VOL_BASE, SVOICE_VOL_BASE },
  .pitch = SVOICE_PITCH_BASE,
  .sampler = def_sampler,
  .gain = 1.0
};

double m_amp = 1.0;
svoice_t svoices[24];

static void SampleNext(sampler_t *sampler, int len, int16_t *data) {
  sample_t *sample;
  double t;
  int16_t *p, s;
  int loop_len;
  int i, idx;
  
  sample = sampler->sample;
  if (!sample) {
    memset(data, 0, len*2*sizeof(int16_t));
    return;
  }
  p = data;
  for (i=0;i<len;i++) {
    idx = static_cast<int>(sampler->t);
    t = sampler->t - idx;
    if (sample->loop_idx && idx >= sample->len) {
      /* add negative index to go back to loop start */
      sampler->t += sample->loop_idx;
      idx = static_cast<int>(sampler->t);
    }
    if (idx == sample->len-1) { --idx; t+=1.0; }
    else if (idx >= sample->len) { 
      sampler->done=1;
      break; 
    }
    s = sample->data[idx];
    s+=t*(sample->data[idx+1]-s);
    *(p++) = static_cast<int16_t>(s*sampler->amp[0]*m_amp);
    *(p++) = static_cast<int16_t>(s*sampler->amp[1]*m_amp);
    sampler->t += sampler->freq;
  }
  for (;i<len;i++) {
    *(p++) = 0;
    *(p++) = 0;
  }
}

static void AudioCallback(void *userdata, uint8_t *stream, int size) {
  svoice_t *svoice;
  sampler_t *sampler;
  int32_t *p32, buf32[2048];
  int16_t *p16, buf16[2048];
  int i, j, len;
  
  len = size/(2*sizeof(int16_t));
  memset(buf32, 0, len*2*sizeof(int32_t));
  for (i=0;i<24;i++) {
    svoice = &svoices[i];
    if (!svoice->on) { continue; }
    if (!svoice->callback) {
      sampler = &svoice->sampler;
      SampleNext(sampler, len, buf16);
      if (sampler->done)
        svoice->on = 0;
    }
    else { /* sampler override */
      svoice_callback_t callback;
      float amp[2], freq;
      callback = svoice->callback;
      amp[0] = static_cast<double>(svoice->vol[0]) / SVOICE_VOL_BASE;
      amp[1] = static_cast<double>(svoice->vol[1]) / SVOICE_VOL_BASE; 
      freq = static_cast<double>(svoice->pitch) / SVOICE_PITCH_BASE;
      callback(i, amp, freq, len, buf16);
    }
    p32 = buf32;
    p16 = buf16;
    for (j=0;j<len;j++) {
      *(p32++) += static_cast<int32_t>(*(p16++))*svoice->gain;
      *(p32++) += static_cast<int32_t>(*(p16++))*svoice->gain;
    }
  } 
  p32 = buf32;
  p16 = reinterpret_cast<int16_t*>(stream); 
  for (i=0;i<len;i++) {
    *(p16++) = SwMixToSampleOrSilence(*(p32++), game_settings.mute);
    *(p16++) = SwMixToSampleOrSilence(*(p32++), game_settings.mute);
  }
}

void SwAudioInit() {
  SDL_AudioSpec spec;
  svoice_t *voice;
  sampler_t *sampler;
  int i;

  m_amp = 1.0;
  for (i=0;i<24;i++)
    svoices[i] = def_svoice;
  spec.freq = 44100;
  spec.callback = AudioCallback;
  spec.format = AUDIO_S16;
  spec.samples = 64;
  spec.channels = 2;
  if (SDL_OpenAudio(&spec, 0) < 0) {
    printf("Error initializing audio: %s\n", SDL_GetError());
    return;
  }
  SDL_PauseAudio(0);  
}

void SwAudioKill() {
  int i;

  /* stop the audio thread first (closing waits for it): it mixes from
     the samples freed below */
  SDL_CloseAudio();
  for (i=0;i<24;i++) {
    SwUnloadSample(i);
  }
}

/* keep the audio thread from mixing until released, to free what it mixes from */
void SwAudioHold() {
  SDL_LockAudio();
}

void SwAudioRelease() {
  SDL_UnlockAudio();
}

void SwSetMVol(uint32_t vol) {
  m_amp = static_cast<double>(vol) / 0x7F;  
}

/* a sample of size bytes of pcm, looping from loop_offs bytes in (-1 for none) */
static sample_t *NewSample(uint8_t *pcm, size_t size, int loop_offs) {
  sample_t *sample;
  int loop_idx;

  sample = static_cast<sample_t*>(malloc(sizeof(sample_t)+size+sizeof(int16_t)));
  sample->len = size/sizeof(int16_t);
  sample->loop_idx = 0;
  if (loop_offs != -1) {
    loop_idx = loop_offs/sizeof(int16_t);
    sample->loop_idx = loop_idx - sample->len;
  }
  memcpy(sample->data, pcm, size);
  /* used when interpolating looping samples */
  sample->data[sample->len] = sample->data[0];
  return sample;
}

static void SwapVoiceSample(int voice_idx, sample_t *sample) {
  SwAudioHold(); /* the audio thread may be mixing the old sample */
  SwUnloadSample(voice_idx);
  svoices[voice_idx].sampler.sample = sample;
  SwAudioRelease();
}

uint8_t pcm_buf[0x80000];
void SwLoadSample(int voice_idx, uint8_t *data, size_t size) {
  int loop_offs;

  size -= 32;
  size = ADPCMToPCM16(data, size, pcm_buf, &loop_offs);
  SwapVoiceSample(voice_idx, NewSample(pcm_buf, size, loop_offs));
}

void SwUnloadSample(int voice_idx) {
  svoice_t *svoice;
  sampler_t *sampler;

  svoice = &svoices[voice_idx];
  sampler = &svoice->sampler;
  free(sampler->sample);
  sampler->sample = 0; /* so nothing mixes or frees it again */
}

int SwVoiceHasSample(int voice_idx) {
  return svoices[voice_idx].sampler.sample != 0;
}

void SwNoteOn(int voice_idx) {
  svoice_t *svoice;
  sampler_t *sampler;

  svoice = &svoices[voice_idx]; 
  if (!svoice->on) {
    svoice->on = 1;
    sampler = &svoice->sampler;
    sampler->done = 0;
    sampler->t = 0;
    sampler->amp[0] = static_cast<double>(svoice->vol[0]) / SVOICE_VOL_BASE;
    sampler->amp[1] = static_cast<double>(svoice->vol[1]) / SVOICE_VOL_BASE; 
    sampler->freq = static_cast<double>(svoice->pitch) / SVOICE_PITCH_BASE;
  }
}

void SwNoteOff(int voice_idx) {
  svoice_t *svoice;
  
  svoice = &svoices[voice_idx];
  if (svoice->on) {
    svoice->on = 0;
  }
}

void SwVoiceSetVolume(int voice_idx, uint32_t voll, uint32_t volr) {
  svoice_t *svoice;
  sampler_t *sampler;

  svoice = &svoices[voice_idx];
  sampler = &svoice->sampler;
  svoice->vol[0] = limit(voll,0,0x3FFF);
  svoice->vol[1] = limit(volr,0,0x3FFF);
  sampler->amp[0] = static_cast<double>(svoice->vol[0]) / SVOICE_VOL_BASE;
  sampler->amp[1] = static_cast<double>(svoice->vol[1]) / SVOICE_VOL_BASE;
}

void SwVoiceSetPitch(int voice_idx, uint32_t pitch) {
  svoice_t *svoice;
  sampler_t *sampler;

  svoice = &svoices[voice_idx];
  sampler = &svoice->sampler;
  svoice->pitch = pitch;
  sampler->freq = static_cast<double>(svoice->pitch) / SVOICE_PITCH_BASE;
}

void SwGetAllKeysStatus(uint8_t *status) {
  svoice_t *svoice;
  int i;

  for (i=0;i<24;i++) {
    svoice = &svoices[i];
    status[i] = svoice->on;
  }
}

void SwVoiceSetCallback(int voice_idx, svoice_callback_t callback) {
  svoice_t *svoice;

  svoice = &svoices[voice_idx];
  svoice->on = 1;
  svoice->callback = callback; 
}

void SwVoiceSetGain(int voice_idx, float gain) {
  svoice_t *svoice;

  svoice = &svoices[voice_idx];
  svoice->gain = gain; 
}
