#include <string.h>
#include <vector>
#include "utest.h"
#include "pc/sound/util.h"

typedef std::vector<uint8_t> Bytes;

#define SEQ_HEADER_SIZE 13
#define MID_HEADER_SIZE 37 /* the file and track headers, tempo and time signature */

static void Append(Bytes *to, const Bytes &bytes) {
  to->insert(to->end(), bytes.begin(), bytes.end());
}

/* a song of events, with end markers after it to stop a conversion that misses the song's own */
static Bytes CreateSong(const Bytes &events) {
  Bytes song(SEQ_HEADER_SIZE);

  Append(&song, events);
  for (int i=0;i<3;i++) { Append(&song, {0, 0, 0, 0, 0xFF, 0x2F, 0, 0}); }
  return song;
}

/* the midi events SeqToMid makes of a song of events */
static Bytes ConvertEvents(const Bytes &events) {
  Bytes song = CreateSong(events), mid(0x1000);
  size_t size = SeqToMid(song.data(), song.data() + song.size(), mid.data(), nullptr);

  return Bytes(mid.begin() + MID_HEADER_SIZE, mid.begin() + size);
}

/* how much of a song of events SeqToMid reads, without the header */
static size_t EventBytesRead(const Bytes &events) {
  Bytes song = CreateSong(events), mid(0x1000);
  size_t read;

  SeqToMid(song.data(), song.data() + song.size(), mid.data(), &read);
  return read - SEQ_HEADER_SIZE;
}

/* the midi's size when the song data stops after size bytes of a song of events */
static size_t ConvertedSize(const Bytes &events, size_t size) {
  Bytes song = CreateSong(events), mid(0x1000);

  return SeqToMid(song.data(), song.data() + size, mid.data(), nullptr);
}

UTEST(seq_to_mid, song_data_too_short_for_a_song_converts_to_nothing) {
  ASSERT_EQ(ConvertedSize({0, 0xFF, 0x2F, 0}, SEQ_HEADER_SIZE - 1), (size_t)0);
}

UTEST(seq_to_mid, song_without_an_end_marker_converts_to_nothing) {
  Bytes events = {0, 0x90, 60, 100, 0, 0x90, 60, 0};

  ASSERT_EQ(ConvertedSize(events, SEQ_HEADER_SIZE + events.size()), (size_t)0);
}

UTEST(seq_to_mid, song_cut_off_in_its_end_marker_converts_to_nothing) {
  ASSERT_EQ(ConvertedSize({0, 0xFF, 0x2F, 0}, SEQ_HEADER_SIZE + 2), (size_t)0);
}

UTEST(seq_to_mid, song_ends_at_its_end_marker_after_a_two_byte_delay) {
  Bytes events = {0, 0x90, 60, 100, 0x81, 0x16, 0x96, 36, 0, 0, 0xFF, 0x2F, 0};

  ASSERT_EQ(EventBytesRead(events), events.size());
}

UTEST(seq_to_mid, tempo_change_after_a_two_byte_delay_gets_its_length) {
  Bytes events = {0, 0x90, 60, 100, 0x81, 0x16, 0xFF, 0x51, 7, 8, 9, 0, 0xFF, 0x2F, 0};
  Bytes expected = {0, 0x90, 60, 100, 0x81, 0x16, 0xFF, 0x51, 3, 7, 8, 9, 0, 0xFF, 0x2F, 0};

  ASSERT_TRUE(ConvertEvents(events) == expected);
}

UTEST(seq_to_mid, song_ends_at_its_end_marker_after_a_one_byte_delay) {
  Bytes events = {0, 0x90, 60, 100, 0x7F, 0x96, 36, 0, 0, 0xFF, 0x2F, 0};

  ASSERT_EQ(EventBytesRead(events), events.size());
}

UTEST(seq_to_mid, song_ends_at_its_end_marker_after_a_four_byte_delay) {
  Bytes events = {0, 0x90, 60, 100, 0x81, 0x80, 0x80, 0, 36, 0, 0, 0xFF, 0x2F, 0};

  ASSERT_EQ(EventBytesRead(events), events.size());
}

UTEST(seq_to_mid, song_ends_at_an_end_marker_with_a_two_byte_delay) {
  Bytes events = {0, 0x90, 60, 100, 0x81, 0x16, 0xFF, 0x2F, 0};

  ASSERT_EQ(EventBytesRead(events), events.size());
}

UTEST(seq_to_mid, program_change_has_one_data_byte) {
  Bytes events = {0, 0xC2, 5, 0, 0xFF, 0x2F, 0};

  ASSERT_EQ(EventBytesRead(events), events.size());
}

UTEST(seq_to_mid, event_without_a_status_is_as_long_as_the_last_event) {
  Bytes events = {0, 0xC2, 5, 0, 6, 0, 0xFF, 0x2F, 0};

  ASSERT_EQ(EventBytesRead(events), events.size());
}

UTEST(seq_to_mid, note_is_copied_as_it_is) {
  Bytes events = {0, 0x90, 60, 100, 0, 0xFF, 0x2F, 0};

  ASSERT_TRUE(ConvertEvents(events) == events);
}
