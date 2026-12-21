/*
 * fluidsynth pc midi backend
 */
#include <fluidsynth.h>

#include "midi.h"
#include "audio.h"
#include "util.h"
#include "formats/smf.h"
#include "formats/psx.h"
#include "pc/time.h"
#include "pc/audiosong.h"
#include "stream.h"
#include "common.h"
#include "ns.h"

extern int seq_count;
extern lid_t cur_lid;
extern uint8_t *vabs[2];

typedef struct {
  fluid_synth_t *synth;
  fluid_player_t *player;
  int sfid;
  float vol[2];
  int fading;
  uint32_t fade_start;
  uint32_t fade_len;
  float fade_vol[2];
  float fade_rate;
} midi_context_t;

static const midi_context_t def_context = {
  .sfid = -1,
  .vol = { 1.0, 1.0 }
};

fluid_settings_t *settings;
fluid_sfloader_t *loader = 0;
midi_context_t midi_contexts[2] = { 0 };

/* a custom level's audio song, playing as the level's music (its first
   track) in place of the midi; kept loaded while the level's music reopens */
static stream_song level_audio_song;
static char level_audio_song_path[AUDIO_SONG_PATH_MAX];
static int has_audio_song;

/* in-memory sf2 loader */
typedef struct {
  char dummy[4];
  uint8_t *data;
  size_t size;
} mbuf_t;

typedef struct {
  uint8_t *start;
  uint8_t *end;
  uint8_t *p;
} mstream_t;

static void *mem_open(const char *filename) {
  mstream_t *stream;
  const mbuf_t *buf;

  buf = reinterpret_cast<const mbuf_t*>(filename);
  stream = static_cast<mstream_t*>(malloc(sizeof(mstream_t)));
  stream->start = buf->data;
  stream->end = buf->data + buf->size;
  stream->p = buf->data;
  return stream;
}
static int mem_read(void *buf, fluid_long_long_t count, void *handle) {
  mstream_t *stream;

  stream = static_cast<mstream_t*>(handle);
  memcpy(buf, stream->p, count);
  stream->p += count;
  return FLUID_OK;
}
static int mem_seek(void *handle, fluid_long_long_t offset, int origin) {
  mstream_t *stream;

  stream = static_cast<mstream_t*>(handle);
  if (origin==SEEK_SET)
    stream->p = stream->start + offset;
  else if (origin==SEEK_CUR)
    stream->p += offset;
  else if (origin==SEEK_END)
    stream->p = stream->end + offset;
  return FLUID_OK;
}
static int mem_close(void *handle) {
  mstream_t *stream;

  stream = static_cast<mstream_t*>(handle);
  free(stream);
  return FLUID_OK;
}
static fluid_long_long_t mem_tell(void *handle) {
  mstream_t *stream;
  fluid_long_long_t offset;

  stream = static_cast<mstream_t*>(handle);
  offset = stream->p - stream->start;
  return offset;
}

static void SwPlayerProcess(midi_context_t *context, int ch, float amp[2], float freq, int len, int16_t *data) {
  fluid_synth_t *synth;
  float *vol;
  int16_t *s, *d;
  int16_t buf[2048];
  int i;

  vol = context->vol;
  synth = context->synth;
  fluid_synth_write_s16(synth, len, buf, 0, 2, buf, 1, 2);
  d = data;
  s = buf;
  for (i=0;i<len;i++) {
    *(d++) = (int16_t)(*(s++)*vol[0]);
    *(d++) = (int16_t)(*(s++)*vol[1]);
  }
}

/* track i of the music from the level's audio song: the song as the first
   track at its volume, and the second (aku aku's song) silent, so the
   level's song keeps playing through his invincibility */
static void SwAudioSongProcess(midi_context_t *context, int i, int len, int16_t *data) {
  int16_t *d;
  int j;

  if (i != 0) {
    memset(data, 0, len*2*sizeof(int16_t));
    return;
  }
  StreamSongRead(&level_audio_song, data, len);
  d = data;
  for (j=0;j<len;j++) {
    *d = (int16_t)(*d*context->vol[0]); d++;
    *d = (int16_t)(*d*context->vol[1]); d++;
  }
}

void SwMidiProcess(int ch, float amp[2], float freq, int len, int16_t *data) {
  midi_context_t *context;
  int32_t *p32, buf32[2048];
  int16_t *p16, buf16[2048];
  int i, j;

  memset(buf32, 0, 2048*sizeof(int32_t));
  memset(buf16, 0, 2048*sizeof(int16_t));
  for (i=0;i<2;i++) {
    context = &midi_contexts[i];
    if (context->fading) {
      float *vol, *fade_vol, fade_rate;
      int ticks, fade_start, fade_len;
      vol = context->vol;
      fade_vol = context->fade_vol;
      fade_start = context->fade_start;
      fade_len = context->fade_len;
      fade_rate = context->fade_rate;
      ticks = GetTicksElapsed() / 34;
      ticks -= fade_start;
      vol[0] = fade_vol[0] + ((float)ticks*fade_rate); 
      vol[1] = fade_vol[1] + ((float)ticks*fade_rate);
      if (ticks > fade_len)
        context->fading = 0;
    }
    if (has_audio_song) { SwAudioSongProcess(context, i, len, buf16); }
    else { SwPlayerProcess(context, ch, amp, freq, len, buf16); }
    p16 = buf16;
    p32 = buf32;
    for (j=0;j<len;j++) {
      *(p32++) += (int32_t)*(p16++);
      *(p32++) += (int32_t)*(p16++);
    }
  }
  p16 = data;
  p32 = buf32;
  for (i=0;i<len;i++) {
    *(p16++) = *(p32++)/2;
    *(p16++) = *(p32++)/2;
  }
}

/* each level calls it, but the synths are made once: MidiKill only unloads a level's songs */
void SwMidiInit() {
  midi_context_t *context;
  fluid_synth_t *synth;
  int i;

  if (settings) { return; }
  settings = new_fluid_settings();
  loader = new_fluid_defsfloader(settings);
  fluid_sfloader_set_callbacks(loader,
    mem_open,mem_read,mem_seek,mem_tell,mem_close);
  for (i=0;i<2;i++) {
    context = &midi_contexts[i];
    *context = def_context;
    synth = new_fluid_synth(settings);
    fluid_synth_add_sfloader(synth, loader);
    context->synth = synth;
  }
}

void SwMidiKill() {
  midi_context_t *context;
  fluid_synth_t *synth;
  fluid_player_t *player;
  int i, sfid;

  for (i=0;i<2;i++) {
    context = &midi_contexts[i];
    synth = context->synth;
    player = context->player;
    sfid = context->sfid;
    if (player) {
      fluid_player_stop(player);
      delete_fluid_player(player);
    }
    if (sfid != -1)
      fluid_synth_sfunload(synth, sfid, 1);
    delete_fluid_synth(synth);
  }
  delete_fluid_sfloader(loader);
  delete_fluid_settings(settings);
  settings = 0;
}

/* loads the custom level's audio song, if it has one (once: the level's music reopens as it plays) */
static void SwOpenAudioSong() {
  const audio_song *own;

  own = AudioSongToPlay(cur_lid == LID_TEST);
  if (own && has_audio_song && strcmp(own->path, level_audio_song_path) == 0) {
    StreamSongStop(&level_audio_song);
    return;
  }
  SwAudioHold(); /* the audio thread may be reading the old song */
  StreamSongFree(&level_audio_song);
  level_audio_song_path[0] = 0;
  has_audio_song = 0;
  SwAudioRelease();
  if (!own) { return; }
  has_audio_song = StreamSongLoad(own->path, own->volume / 100.0f, &level_audio_song);
  if (!has_audio_song) {
    fprintf(stderr, "could not play %s, so the level plays its music\n", own->path);
    return;
  }
  snprintf(level_audio_song_path, sizeof(level_audio_song_path), "%s", own->path);
}

/* the audio thread renders the players' synths, which run their players, so hold it */
static void SwUnloadMusic(int count) {
  midi_context_t *context;
  fluid_synth_t *synth;
  fluid_player_t *player;
  int i, sfid;

  SwAudioHold();
  for (i=0;i<count;i++) {
    context = &midi_contexts[i];
    synth = context->synth;
    sfid = context->sfid;
    player = context->player;
    if (player) {
      fluid_player_stop(player);
      delete_fluid_player(player);
    }
    if (sfid != -1)
      fluid_synth_sfunload(synth, sfid, 1);
    *context = def_context;
    context->synth = synth;
  }
  SwAudioRelease();
}

#define SF2_BUFFER_SIZE  0x400000
#define MIDI_BUFFER_SIZE 0x100000

static void SwLoadSoundBank(uint8_t *vab, uint8_t *sf2, int count) {
  mbuf_t buf;
  int i;

  strcpy(buf.dummy, "buf");
  buf.data = sf2;
  buf.size = VabToSf2(vab, sf2);
  for (i=0;i<count;i++) {
    midi_contexts[i].sfid = fluid_synth_sfload(midi_contexts[i].synth,
      reinterpret_cast<const char*>(&buf), 0);
  }
}

static void SwLoadSongs(uint8_t *sep, uint8_t *midi_data, int count) {
  midi_context_t *context;
  size_t seq_size, mid_size;
  size_t midi_sizes[32];
  uint8_t *seq, *mid;
  int i;

  mid = midi_data;
  seq = reinterpret_cast<PThd*>(sep)->data;
  for (i=0;i<count;i++) {
    mid_size = SeqToMid(seq, mid, &seq_size);
    midi_sizes[i] = mid_size;
    mid += mid_size;
    seq += seq_size;
  }
  mid = midi_data;
  for (i=0;i<count;i++) {
    context = &midi_contexts[i];
    context->player = new_fluid_player(context->synth);
    fluid_player_add_mem(context->player, mid, midi_sizes[i]);
    fluid_player_stop(context->player);
    mid += midi_sizes[i];
  }
}

/* the game is 32-bit: short of memory, a level plays without its music rather than crashing */
int16_t SwSepOpen(uint8_t *sep, int vab_id, int count) {
  uint8_t *sf2, *midi_data;

  SwOpenAudioSong();
  SwUnloadMusic(count);
  sf2 = static_cast<uint8_t*>(malloc(SF2_BUFFER_SIZE));
  midi_data = static_cast<uint8_t*>(malloc(MIDI_BUFFER_SIZE));
  if (sf2 && midi_data) {
    SwLoadSoundBank(vabs[vab_id], sf2, count);
    SwLoadSongs(sep, midi_data, count);
  }
  else
    fprintf(stderr, "not enough memory for the level's music, so it plays without it\n");
  free(sf2);
  free(midi_data);
  return 0;
}

void SwSepClose(int san) {
  SwUnloadMusic(2);
}

void SwSepSetVol(int san, int seq_num, uint32_t voll, uint32_t volr) {
  midi_context_t *context;

  context = &midi_contexts[seq_num];
  context->vol[0] = (double)voll/0x7F;
  context->vol[1] = (double)volr/0x7F;
}

#define PLAY_FOREVER 1 /* SsSeqPlay's play mode that repeats the track */

static int LoopCount(int mode, int loops) {
  if (mode == PLAY_FOREVER) { return -1; }
  return loops;
}

/* a track has no player when there wasn't the memory for the level's music */
void SwSepPlay(int san, int seq_num, int mode, int loops) {
  fluid_player_t *player;

  player = midi_contexts[seq_num].player;
  if (player) {
    fluid_player_set_loop(player, LoopCount(mode, loops));
    fluid_player_seek(player, 0);
    fluid_player_play(player);
  }
  if (has_audio_song && seq_num == 0) { StreamSongPlay(&level_audio_song); }
}

void SwSepStop(int san, int seq_num) {
  fluid_player_t *player;

  player = midi_contexts[seq_num].player;
  if (player) {
    fluid_player_stop(player);
    fluid_player_seek(player, 0);
  }
  if (has_audio_song && seq_num == 0) { StreamSongStop(&level_audio_song); }
}

void SwSepPause(int san, int seq_num) {
  fluid_player_t *player;

  player = midi_contexts[seq_num].player;
  if (player) { fluid_player_stop(player); }
}

void SwSepReplay(int san, int seq_num) {
  fluid_player_t *player;

  player = midi_contexts[seq_num].player;
  if (player) { fluid_player_play(player); }
}

void SwSepSetCrescendo(int san, int seq_num, uint32_t vol, int ticks) {
  midi_context_t *context;
  fluid_player_t *player;
  int base;

  context = &midi_contexts[seq_num];
  player = context->player;
  base = GetTicksElapsed() / 34;
  context->fade_start = base;
  context->fade_len = ticks;
  context->fade_vol[0] = context->vol[0];
  context->fade_vol[1] = context->vol[1];
  context->fade_rate = ((double)vol/0x7F)/(double)ticks;
  context->fading = 1;
}

void SwSepSetDecrescendo(int san, int seq_num, uint32_t vol, int ticks) {
  midi_context_t *context;
  fluid_player_t *player;
  int base;

  context = &midi_contexts[seq_num];
  player = context->player;
  base = GetTicksElapsed() / 34;
  context->fade_start = base;
  context->fade_len = ticks;
  context->fade_vol[0] = context->vol[0];
  context->fade_vol[1] = context->vol[1];
  context->fade_rate = -((double)vol/0x7F)/(double)ticks;
  context->fading = 1;
}
