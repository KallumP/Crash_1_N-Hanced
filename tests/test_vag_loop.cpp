#include <string.h>
#include "utest.h"
#include "pc/sound/util.h"
#include "pc/sound/formats/psx.h"

#define LOOP_END    1
#define LOOP_REPEAT 2
#define LOOP_START  4
#define LINE_BYTES  (28 * (int)sizeof(int16_t))
#define NO_LOOP     -1
#define MAX_LINES   8

/* where the wave of silent lines with these flags loops from, in pcm bytes */
static int WaveLoop(const uint8_t *flags, int count) {
  VagLine lines[MAX_LINES];
  int16_t pcm[MAX_LINES * 28];
  int i, loop;

  memset(lines, 0, sizeof(lines));
  for (i=0;i<count;i++)
    lines[i].flags = flags[i];
  ADPCMToPCM16((uint8_t*)lines, count * sizeof(VagLine), (uint8_t*)pcm, &loop);
  return loop;
}

UTEST(vag_loop, a_repeating_wave_loops_from_its_loop_start) {
  const uint8_t flags[] = { 0, LOOP_START, 0, LOOP_END | LOOP_REPEAT };
  ASSERT_EQ(LINE_BYTES, WaveLoop(flags, 4));
}

UTEST(vag_loop, a_wave_that_repeats_from_its_first_line_loops_from_the_start) {
  const uint8_t flags[] = { LOOP_START, 0, LOOP_END | LOOP_REPEAT };
  ASSERT_EQ(0, WaveLoop(flags, 3));
}

UTEST(vag_loop, a_repeating_wave_without_a_loop_start_loops_from_the_start) {
  const uint8_t flags[] = { 0, 0, LOOP_END | LOOP_REPEAT };
  ASSERT_EQ(0, WaveLoop(flags, 3));
}

UTEST(vag_loop, a_wave_that_ends_without_repeating_has_no_loop) {
  const uint8_t flags[] = { 0, 0, LOOP_START, LOOP_END };
  ASSERT_EQ(NO_LOOP, WaveLoop(flags, 4));
}

UTEST(vag_loop, a_wave_with_no_end_has_no_loop) {
  const uint8_t flags[] = { 0, 0, LOOP_START };
  ASSERT_EQ(NO_LOOP, WaveLoop(flags, 3));
}

/* the game's looping samples set the repeat bit on every line, and run out before their end line */
UTEST(vag_loop, a_wave_that_runs_out_on_a_repeating_line_loops_from_its_loop_start) {
  const uint8_t flags[] = { LOOP_REPEAT, LOOP_REPEAT, LOOP_START | LOOP_REPEAT, LOOP_REPEAT };
  ASSERT_EQ(2 * LINE_BYTES, WaveLoop(flags, 4));
}
