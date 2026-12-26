#include <string.h>
#include "utest.h"
#include "counting_audio.h"
#include "fake_fluidsynth.h"
#include "pc/sound/midi.h"
#include "pc/sound/formats/psx.h"

#define VAB_ID       0
#define TRACKS       1
#define VAB_SIZE     0x10000
#define SEQ_HEADER   (sizeof(PThd) + sizeof(SThd))

extern "C" { extern uint8_t *vabs[16]; }

/* a sound bank of nothing, and one track that ends at once */
static void OpenEmptySong() {
  static uint8_t vab[VAB_SIZE];
  static uint8_t sep[SEQ_HEADER + 3];
  static const uint8_t end_of_track[] = { 0x00, 0xFF, 0x2F };

  memcpy(sep + SEQ_HEADER, end_of_track, sizeof(end_of_track));
  vabs[VAB_ID] = vab;
  SwSepOpen(sep, sizeof(sep), VAB_ID, TRACKS);
}

UTEST(midi_hold, the_audio_thread_mixes_nothing_while_the_music_is_unloaded) {
  OpenCountingAudio();
  SwMidiInit();
  OpenEmptySong();
  FakeFluidReset();
  SwSepClose(0);
  CloseCountingAudio();
  ASSERT_GT(FakeFluidUnloads(), 0); /* or nothing was watched */
  ASSERT_FALSE(FakeFluidMixedWhileUnloading());
}
