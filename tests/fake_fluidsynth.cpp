#include <fluidsynth.h>
#include <SDL2/SDL.h>
#include "fake_fluidsynth.h"
#include "counting_audio.h"

#define WATCH_FOR 20 /* ms; the dummy driver mixes every few ms */
#define SFONT_ID  1

static char anything;
static int unloads;
static int mixed_while_unloading;
static int synths_made;

template <typename T> static T *Fake() {
  return reinterpret_cast<T *>(&anything);
}

/* the real calls free what the audio thread may be rendering */
static void WatchTheAudioThread() {
  int before;

  before = CountedMixes();
  SDL_Delay(WATCH_FOR);
  if (CountedMixes() != before) { mixed_while_unloading = 1; }
  unloads++;
}

void FakeFluidReset() {
  unloads = 0;
  mixed_while_unloading = 0;
}

int FakeFluidUnloads() {
  return unloads;
}

int FakeFluidMixedWhileUnloading() {
  return mixed_while_unloading;
}

int FakeFluidSynthsMade() {
  return synths_made;
}

fluid_settings_t *new_fluid_settings() { return Fake<fluid_settings_t>(); }
void delete_fluid_settings(fluid_settings_t *settings) {}
fluid_sfloader_t *new_fluid_defsfloader(fluid_settings_t *settings) { return Fake<fluid_sfloader_t>(); }
void delete_fluid_sfloader(fluid_sfloader_t *loader) {}
fluid_synth_t *new_fluid_synth(fluid_settings_t *settings) {
  synths_made++;
  return Fake<fluid_synth_t>();
}
void delete_fluid_synth(fluid_synth_t *synth) {}
void fluid_synth_add_sfloader(fluid_synth_t *synth, fluid_sfloader_t *loader) {}
int fluid_synth_sfload(fluid_synth_t *synth, const char *filename, int reset_presets) { return SFONT_ID; }

int fluid_sfloader_set_callbacks(fluid_sfloader_t *loader, fluid_sfloader_callback_open_t open,
  fluid_sfloader_callback_read_t read, fluid_sfloader_callback_seek_t seek,
  fluid_sfloader_callback_tell_t tell, fluid_sfloader_callback_close_t close) {
  return FLUID_OK;
}

int fluid_synth_sfunload(fluid_synth_t *synth, int id, int reset_presets) {
  WatchTheAudioThread();
  return FLUID_OK;
}

fluid_player_t *new_fluid_player(fluid_synth_t *synth) { return Fake<fluid_player_t>(); }

void delete_fluid_player(fluid_player_t *player) {
  WatchTheAudioThread();
}

int fluid_player_add_mem(fluid_player_t *player, const void *buffer, size_t len) { return FLUID_OK; }
int fluid_player_play(fluid_player_t *player) { return FLUID_OK; }
int fluid_player_stop(fluid_player_t *player) { return FLUID_OK; }
int fluid_player_seek(fluid_player_t *player, int ticks) { return FLUID_OK; }
int fluid_player_set_loop(fluid_player_t *player, int loop) { return FLUID_OK; }

int fluid_synth_write_s16(fluid_synth_t *synth, int len, void *lout, int loff, int lincr,
  void *rout, int roff, int rincr) {
  return FLUID_OK;
}
