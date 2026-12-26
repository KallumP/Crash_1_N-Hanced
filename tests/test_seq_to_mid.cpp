#include <vector>
#include "utest.h"
#include "pc/sound/util.h"
#include "pc/sound/formats/psx.h"
#include "pc/sound/formats/smf.h"

typedef std::vector<uint8_t> Bytes;

#define TEMPO_AT          (sizeof(MThd) + sizeof(MTrk))
#define TIME_SIGNATURE_AT (TEMPO_AT + sizeof(MMev) + sizeof(MTmp))
#define EVENTS_AT         (TIME_SIGNATURE_AT + sizeof(MMev) + sizeof(MTsg))

static const Bytes SONG_HEADER = {
  0, 0,             /* song number */
  0x01, 0x80,       /* ticks per quarter note */
  0x07, 0xA1, 0x20, /* tempo */
  3, 2,             /* time signature */
  0, 0, 0, 0        /* length */
};
static const Bytes NOTE = {0, 0x90, 60, 100};
static const Bytes TEMPO_CHANGE = {0, 0xFF, 0x51, 7, 8, 9};
static const Bytes PROGRAM_CHANGE = {0, 0xC2, 5};
static const Bytes END = {0, 0xFF, 0x2F, 0};

static Bytes Join(const std::vector<Bytes> &parts) {
  Bytes joined;

  for (const Bytes &part : parts) { joined.insert(joined.end(), part.begin(), part.end()); }
  return joined;
}

/* the midi of the first size bytes of song */
static Bytes ConvertStart(Bytes song, size_t size) {
  Bytes mid(0x1000);

  mid.resize(SeqToMid(song.data(), song.data() + size, mid.data(), nullptr));
  return mid;
}

static Bytes ConvertEvents(const Bytes &events) {
  Bytes song = Join({SONG_HEADER, events});
  Bytes mid = ConvertStart(song, song.size());

  if (mid.empty()) { return mid; }
  return Bytes(mid.begin() + EVENTS_AT, mid.end());
}

/* events, then more notes and another end marker that a conversion shouldn't reach */
static size_t EventBytesRead(const Bytes &events) {
  Bytes song = Join({SONG_HEADER, events, NOTE, NOTE, END}), mid(0x1000);
  size_t read = 0;

  SeqToMid(song.data(), song.data() + song.size(), mid.data(), &read);
  return read - SONG_HEADER.size();
}

static Bytes ConvertedPart(size_t at, size_t size) {
  Bytes song = Join({SONG_HEADER, END});
  Bytes mid = ConvertStart(song, song.size());

  return Bytes(mid.begin() + at, mid.begin() + at + size);
}

#define ASSERT_BYTES(expected, actual) do { \
  Bytes want = expected, got = actual; \
  ASSERT_EQ(want.size(), got.size()); \
  for (size_t i=0;i<want.size();i++) { ASSERT_EQ(want[i], got[i]); } \
} while (0)

UTEST(seq_to_mid, song_data_too_short_for_a_song_converts_to_nothing) {
  ASSERT_EQ((size_t)0, ConvertStart(Join({SONG_HEADER, END}), SONG_HEADER.size() - 1).size());
}

UTEST(seq_to_mid, song_without_an_end_marker_converts_to_nothing) {
  Bytes song = Join({SONG_HEADER, NOTE, NOTE});

  ASSERT_EQ((size_t)0, ConvertStart(Join({song, END}), song.size()).size());
}

UTEST(seq_to_mid, song_cut_off_in_its_end_marker_converts_to_nothing) {
  ASSERT_EQ((size_t)0, ConvertStart(Join({SONG_HEADER, END}), SONG_HEADER.size() + 2).size());
}

UTEST(seq_to_mid, song_ends_after_a_note_with_a_one_byte_delay) {
  Bytes events = Join({{0x7F, 0x90, 60, 100}, END});

  ASSERT_EQ(events.size(), EventBytesRead(events));
}

UTEST(seq_to_mid, song_ends_after_a_note_with_a_two_byte_delay) {
  Bytes events = Join({NOTE, {0x81, 0x16, 0x96, 36, 0}, END});

  ASSERT_EQ(events.size(), EventBytesRead(events));
}

UTEST(seq_to_mid, song_ends_after_a_note_with_a_four_byte_delay) {
  Bytes events = Join({{0x81, 0x80, 0x80, 0, 0x90, 60, 100}, END});

  ASSERT_EQ(events.size(), EventBytesRead(events));
}

UTEST(seq_to_mid, song_ends_at_an_end_marker_with_its_own_two_byte_delay) {
  Bytes events = Join({NOTE, {0x81, 0x16, 0xFF, 0x2F, 0}});

  ASSERT_EQ(events.size(), EventBytesRead(events));
}

UTEST(seq_to_mid, tempo_change_after_a_two_byte_delay_gets_its_length) {
  ASSERT_BYTES(Join({NOTE, {0x81, 0x16, 0xFF, 0x51, 3, 7, 8, 9}, END}),
    ConvertEvents(Join({NOTE, {0x81, 0x16, 0xFF, 0x51, 7, 8, 9}, END})));
}

UTEST(seq_to_mid, tempo_change_has_three_data_bytes) {
  ASSERT_BYTES(Join({{0, 0xFF, 0x51, 3, 7, 8, 9}, END}), ConvertEvents(Join({TEMPO_CHANGE, END})));
}

UTEST(seq_to_mid, smpte_offset_has_five_data_bytes) {
  ASSERT_BYTES(Join({{0, 0xFF, 0x54, 5, 1, 2, 3, 4, 5}, END}),
    ConvertEvents(Join({{0, 0xFF, 0x54, 1, 2, 3, 4, 5}, END})));
}

UTEST(seq_to_mid, time_signature_has_four_data_bytes) {
  ASSERT_BYTES(Join({{0, 0xFF, 0x58, 4, 3, 2, 24, 8}, END}),
    ConvertEvents(Join({{0, 0xFF, 0x58, 3, 2, 24, 8}, END})));
}

UTEST(seq_to_mid, key_signature_has_two_data_bytes) {
  ASSERT_BYTES(Join({{0, 0xFF, 0x59, 2, 1, 1}, END}),
    ConvertEvents(Join({{0, 0xFF, 0x59, 1, 1}, END})));
}

UTEST(seq_to_mid, program_change_has_one_data_byte) {
  Bytes events = Join({PROGRAM_CHANGE, END});

  ASSERT_BYTES(events, ConvertEvents(events));
}

UTEST(seq_to_mid, channel_pressure_has_one_data_byte) {
  Bytes events = Join({{0, 0xD0, 5}, END});

  ASSERT_BYTES(events, ConvertEvents(events));
}

UTEST(seq_to_mid, every_other_channel_event_has_two_data_bytes) {
  for (uint8_t status : {0x80, 0x90, 0xA0, 0xB0, 0xE0}) {
    Bytes events = Join({{0, status, 5, 6}, END});

    ASSERT_BYTES(events, ConvertEvents(events));
  }
}

UTEST(seq_to_mid, event_without_a_status_is_as_long_as_the_event_before_it) {
  Bytes events = Join({NOTE, PROGRAM_CHANGE, {0, 6}, END});

  ASSERT_BYTES(events, ConvertEvents(events));
}

UTEST(seq_to_mid, event_without_a_status_skips_a_tempo_change_to_find_its_length) {
  Bytes events = Join({PROGRAM_CHANGE, TEMPO_CHANGE, {0, 6}, END});

  ASSERT_EQ(events.size(), EventBytesRead(events));
}

UTEST(seq_to_mid, midi_header_has_one_track_at_the_songs_ticks_per_quarter_note) {
  ASSERT_BYTES(Bytes({'M','T','h','d', 0, 0, 0, 6, 0, 0, 0, 1, 0x01, 0x80}), ConvertedPart(0, sizeof(MThd)));
}

UTEST(seq_to_mid, midi_track_header_has_the_tracks_length) {
  uint8_t length = EVENTS_AT - TEMPO_AT + END.size();

  ASSERT_BYTES(Bytes({'M','T','r','k', 0, 0, 0, length}), ConvertedPart(sizeof(MThd), sizeof(MTrk)));
}

UTEST(seq_to_mid, midi_starts_with_the_songs_tempo) {
  ASSERT_BYTES(Bytes({0, 0xFF, 0x51, 3, 0x07, 0xA1, 0x20}), ConvertedPart(TEMPO_AT, TIME_SIGNATURE_AT - TEMPO_AT));
}

UTEST(seq_to_mid, midi_has_the_songs_time_signature) {
  ASSERT_BYTES(Bytes({0, 0xFF, 0x58, 4, 3, 2, 24, 8}), ConvertedPart(TIME_SIGNATURE_AT, EVENTS_AT - TIME_SIGNATURE_AT));
}
