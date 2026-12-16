#include <SDL2/SDL.h>
#include "utest.h"
#include "counting_audio.h"
#include "pc/sound/audio.h"

#define HELD_FOR 50 /* ms; the dummy driver mixes every few ms */

/* the music frees what the audio thread plays from while it's held */
UTEST(audio_hold, the_audio_thread_mixes_nothing_while_the_audio_is_held) {
  int before, after;

  OpenCountingAudio();
  ASSERT_GT(CountedMixes(), 0); /* or the hold proves nothing */
  SwAudioHold();
  before = CountedMixes();
  SDL_Delay(HELD_FOR);
  after = CountedMixes();
  SwAudioRelease();
  CloseCountingAudio();
  ASSERT_EQ(before, after);
}
