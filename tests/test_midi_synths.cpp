#include "utest.h"
#include "fake_fluidsynth.h"
#include "pc/sound/midi.h"

UTEST(midi_synths, a_new_levels_music_reuses_the_synths) {
  int made;

  SwMidiInit();
  made = FakeFluidSynthsMade();
  SwMidiInit();
  ASSERT_EQ(made, FakeFluidSynthsMade());
}
