#include <string.h>
#include <SDL2/SDL.h>
#include "counting_audio.h"
#include "pc/sound/audio.h"

#define VOICE      5
#define START_WAIT 1000 /* ms for the audio thread to start mixing */

static SDL_atomic_t mixes;

static void CountMix(int id, float amp[2], float freq, int len, int16_t *data) {
  SDL_AtomicAdd(&mixes, 1);
  memset(data, 0, len*2*sizeof(int16_t));
}

void OpenCountingAudio() {
  int waited;

  SDL_SetHint(SDL_HINT_AUDIODRIVER, "dummy");
  SDL_InitSubSystem(SDL_INIT_AUDIO);
  SwAudioInit();
  SDL_AtomicSet(&mixes, 0);
  SwVoiceSetCallback(VOICE, CountMix);
  for (waited=0;waited<START_WAIT && CountedMixes()==0;waited++)
    SDL_Delay(1);
}

void CloseCountingAudio() {
  SwNoteOff(VOICE);
  SwAudioKill();
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

int CountedMixes() {
  return SDL_AtomicGet(&mixes);
}
