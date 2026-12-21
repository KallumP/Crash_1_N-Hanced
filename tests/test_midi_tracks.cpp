#include "utest.h"
#include "fake_fluidsynth.h"
#include "pc/sound/midi.h"

#define TRACK        0
#define PLAY_FOREVER 1

/* both tracks without a player, as when there wasn't the memory for the level's music */
static void NoMusicLoaded() {
  SwMidiInit();
  SwSepClose(0);
  FakeFluidReset();
}

UTEST(midi_tracks, playing_a_track_without_music_calls_no_player) {
  NoMusicLoaded();
  SwSepPlay(0, TRACK, PLAY_FOREVER, 0);
  ASSERT_EQ(0, FakeFluidCallsWithoutAPlayer());
}

UTEST(midi_tracks, stopping_a_track_without_music_calls_no_player) {
  NoMusicLoaded();
  SwSepStop(0, TRACK);
  ASSERT_EQ(0, FakeFluidCallsWithoutAPlayer());
}

UTEST(midi_tracks, pausing_a_track_without_music_calls_no_player) {
  NoMusicLoaded();
  SwSepPause(0, TRACK);
  ASSERT_EQ(0, FakeFluidCallsWithoutAPlayer());
}

UTEST(midi_tracks, resuming_a_track_without_music_calls_no_player) {
  NoMusicLoaded();
  SwSepReplay(0, TRACK);
  ASSERT_EQ(0, FakeFluidCallsWithoutAPlayer());
}
