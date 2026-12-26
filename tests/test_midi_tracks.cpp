#include <string.h>
#include <vector>
#include "utest.h"
#include "fake_fluidsynth.h"
#include "pc/sound/midi.h"
#include "pc/sound/formats/psx.h"

#define TRACK        0
#define PLAY_FOREVER 1

extern "C" { extern uint8_t *vabs[16]; }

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

/* music that says it has two songs but holds one, as the intro's does */
static void OpenTwoTracksWithOneSong() {
  static uint8_t vab[0x10000];
  static const uint8_t end_of_song[] = { 0, 0xFF, 0x2F, 0 };
  size_t header_size = sizeof(PThd) + sizeof(SThd);
  size_t sep_size = header_size + sizeof(end_of_song);
  std::vector<uint8_t> sep(2*sep_size); /* what follows the music looks like another song */

  memcpy(&sep[header_size], end_of_song, sizeof(end_of_song));
  memcpy(&sep[sep_size + sizeof(SThd)], end_of_song, sizeof(end_of_song));
  vabs[0] = vab;
  SwMidiInit();
  SwSepOpen(sep.data(), sep_size, 0, 2);
  FakeFluidReset();
}

UTEST(midi_tracks, a_song_the_music_holds_gets_a_player) {
  OpenTwoTracksWithOneSong();
  SwSepPause(0, 0);
  ASSERT_EQ(1, FakeFluidStops());
}

UTEST(midi_tracks, a_song_the_music_doesnt_hold_gets_no_player) {
  OpenTwoTracksWithOneSong();
  SwSepPause(0, 1);
  ASSERT_EQ(0, FakeFluidStops());
}
