#include "utest.h"
#include "fake_fluidsynth.h"
#include "pc/sound/midi.h"

/* each level starts its music again; new synths each time were never freed, and an
   hour's play ran the game out of memory */
UTEST(midi_synths, a_new_levels_music_makes_no_more_synths) {
  int made;

  SwMidiInit();
  made = FakeFluidSynthsMade();
  SwMidiInit();
  ASSERT_EQ(made, FakeFluidSynthsMade());
}
