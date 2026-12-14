#include <SDL2/SDL.h>
#include "utest.h"
#include "pc/sound/audio.h"

#define VOICE        5
#define START_WAIT   1000 /* ms for the audio thread to start mixing */
#define HELD_FOR     50   /* ms; the dummy driver mixes every few ms */

static SDL_atomic_t mixes;

static void CountMix(int id, float amp[2], float freq, int len, int16_t *data) {
  SDL_AtomicAdd(&mixes, 1);
  memset(data, 0, len*2*sizeof(int16_t));
}

/* a real audio thread, on the driver that plays to nowhere */
static void OpenCountingAudio() {
  int waited;

  SDL_SetHint(SDL_HINT_AUDIODRIVER, "dummy");
  SDL_InitSubSystem(SDL_INIT_AUDIO);
  SwAudioInit();
  SDL_AtomicSet(&mixes, 0);
  SwVoiceSetCallback(VOICE, CountMix);
  for (waited=0;waited<START_WAIT && SDL_AtomicGet(&mixes)==0;waited++)
    SDL_Delay(1);
}

static void CloseCountingAudio() {
  SwNoteOff(VOICE);
  SwAudioKill();
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

/* the music frees what the audio thread plays from while it's held */
UTEST(audio_hold, the_audio_thread_mixes_nothing_while_the_audio_is_held) {
  int before, after;

  OpenCountingAudio();
  ASSERT_GT(SDL_AtomicGet(&mixes), 0); /* or the hold proves nothing */
  SwAudioHold();
  before = SDL_AtomicGet(&mixes);
  SDL_Delay(HELD_FOR);
  after = SDL_AtomicGet(&mixes);
  SwAudioRelease();
  CloseCountingAudio();
  ASSERT_EQ(before, after);
}
