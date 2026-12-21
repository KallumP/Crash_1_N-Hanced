#include "utest.h"
#include "audio.h"

extern "C" int max_midi_voices;

#define VOICE_COUNT         24
#define FIRST_SOUND_VOICE   20 /* the voices below are the music's */
#define BUSY                8
#define FULL_VOLUME         0x3FFF
#define NO_SPATIALIZATION   0x200 /* status_b: the voice plays at its own volume */
#define NEW_SOUND_LIFETIME  100   /* the new sound's sustain counter, as a script sets it with AudioControl */
#define NEARLY_ENDED        1

static gool_object unplaced;

static void FillEveryVoiceAtFullVolume() {
  int i;

  max_midi_voices = FIRST_SOUND_VOICE;
  voice_params.sustain_counter = NEW_SOUND_LIFETIME;
  unplaced.status_b = NO_SPATIALIZATION;
  for (i=FIRST_SOUND_VOICE;i<VOICE_COUNT;i++) {
    voices[i].flags = BUSY;
    voices[i].sustain_counter = NEARLY_ENDED;
    voices[i].amplitude = FULL_VOLUME;
    voices[i].obj = &unplaced;
  }
}

UTEST(audio_voice_alloc, every_voice_busy_at_full_volume_gives_no_voice) {
  FillEveryVoiceAtFullVolume();
  ASSERT_EQ(-1, AudioVoiceAlloc());
}