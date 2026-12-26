#include <string.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "pc/config.h"
#include "test_files.h"

#define CONFIG_TEST_PATH "build/test_config.cfg"

UTEST(config, splits_name_and_value) {
  char buf[128], *name, *value;

  ASSERT_EQ(1, ConfigParseLine("cross = Z", buf, sizeof(buf), &name, &value));
  ASSERT_STREQ("cross", name);
  ASSERT_STREQ("Z", value);
}

UTEST(config, trims_whitespace_and_line_endings) {
  char buf[128], *name, *value;

  ASSERT_EQ(1, ConfigParseLine("  loading_screen=on \t\r\n", buf, sizeof(buf), &name, &value));
  ASSERT_STREQ("loading_screen", name);
  ASSERT_STREQ("on", value);
}

UTEST(config, splits_on_first_equals) {
  char buf[128], *name, *value;

  ASSERT_EQ(1, ConfigParseLine("r2 = =", buf, sizeof(buf), &name, &value));
  ASSERT_STREQ("r2", name);
  ASSERT_STREQ("=", value);
}

UTEST(config, keeps_spaces_inside_value) {
  char buf[128], *name, *value;

  ASSERT_EQ(1, ConfigParseLine("l1 = Left Shift", buf, sizeof(buf), &name, &value));
  ASSERT_STREQ("Left Shift", value);
}

UTEST(config, blank_and_comment_lines_are_skipped) {
  char buf[128], *name, *value;

  ASSERT_EQ(0, ConfigParseLine("", buf, sizeof(buf), &name, &value));
  ASSERT_EQ(0, ConfigParseLine("  \r\n", buf, sizeof(buf), &name, &value));
  ASSERT_EQ(0, ConfigParseLine("# a = b", buf, sizeof(buf), &name, &value));
  ASSERT_EQ(0, ConfigParseLine("  # indented", buf, sizeof(buf), &name, &value));
}

UTEST(config, missing_parts_are_invalid) {
  char buf[128], *name, *value;

  ASSERT_EQ(-1, ConfigParseLine("cross Z", buf, sizeof(buf), &name, &value));
  ASSERT_EQ(-1, ConfigParseLine("cross =", buf, sizeof(buf), &name, &value));
  ASSERT_EQ(-1, ConfigParseLine("= Z", buf, sizeof(buf), &name, &value));
}

/* records the lines it is given; rejects names starting with "bad" */
typedef struct {
  int calls;
  int last_line_num;
  char last_name[32];
  char last_value[32];
} recorder;

static int record_line(char *name, char *value, const char *path,
  int line_num, void *data) {
  recorder *rec;

  rec = static_cast<recorder*>(data);
  if (strncmp(name, "bad", 3) == 0) { return -1; }
  if (strncmp(name, "skip", 4) == 0) { return 0; }
  rec->calls++;
  rec->last_line_num = line_num;
  snprintf(rec->last_name, sizeof(rec->last_name), "%s", name);
  snprintf(rec->last_value, sizeof(rec->last_value), "%s", value);
  return 1;
}

UTEST(config, load_missing_file_returns_minus_one) {
  recorder rec;

  memset(&rec, 0, sizeof(rec));
  remove(CONFIG_TEST_PATH);
  ASSERT_EQ(-1, ConfigLoad(CONFIG_TEST_PATH, "setting", "name = value", record_line, &rec));
  ASSERT_EQ(0, rec.calls);
}

UTEST(config, load_passes_each_line_with_its_number) {
  recorder rec;

  memset(&rec, 0, sizeof(rec));
  WriteWholeFile(CONFIG_TEST_PATH, "# comment\r\n\r\nfirst = 1\r\nsecond = two words\r\n");
  ASSERT_EQ(2, ConfigLoad(CONFIG_TEST_PATH, "setting", "name = value", record_line, &rec));
  ASSERT_EQ(2, rec.calls);
  ASSERT_EQ(4, rec.last_line_num);
  ASSERT_STREQ("second", rec.last_name);
  ASSERT_STREQ("two words", rec.last_value);
}

UTEST(config, load_counts_only_applied_lines) {
  recorder rec;

  memset(&rec, 0, sizeof(rec));
  /* malformed line, handler-rejected line, handler-skipped line, good line */
  WriteWholeFile(CONFIG_TEST_PATH, "no equals\nbad = 1\nskip = 1\ngood = 1\n");
  ASSERT_EQ(1, ConfigLoad(CONFIG_TEST_PATH, "setting", "name = value", record_line, &rec));
  ASSERT_EQ(1, rec.calls);
  ASSERT_EQ(4, rec.last_line_num);
}

#define CONFIG_COPY_PATH "build/test_config_copy.cfg"

UTEST(config, copying_a_file_copies_its_text) {
  char *copied;

  WriteWholeFile(CONFIG_TEST_PATH, "two_players = on\nspin_ledge_jump = off\n");
  remove(CONFIG_COPY_PATH);
  ASSERT_EQ(1, ConfigCopyFile(CONFIG_TEST_PATH, CONFIG_COPY_PATH));
  copied = ReadWholeFile(CONFIG_COPY_PATH);
  ASSERT_STREQ("two_players = on\nspin_ledge_jump = off\n", copied);
  SDL_free(copied);
}

UTEST(config, copying_a_missing_file_writes_an_empty_one) {
  char *copied;

  remove("build/no_such_config.cfg");
  WriteWholeFile(CONFIG_COPY_PATH, "stale = on\n");
  ASSERT_EQ(1, ConfigCopyFile("build/no_such_config.cfg", CONFIG_COPY_PATH));
  copied = ReadWholeFile(CONFIG_COPY_PATH);
  ASSERT_STREQ("", copied);
  SDL_free(copied);
}

UTEST(config, copying_a_file_longer_than_the_copy_buffer_copies_all_of_it) {
  char text[3000], *copied;

  memset(text, 'a', sizeof(text)-1);
  text[sizeof(text)-1] = 0;
  WriteWholeFile(CONFIG_TEST_PATH, text);
  ASSERT_EQ(1, ConfigCopyFile(CONFIG_TEST_PATH, CONFIG_COPY_PATH));
  copied = ReadWholeFile(CONFIG_COPY_PATH);
  ASSERT_STREQ(text, copied);
  SDL_free(copied);
}

UTEST(config, copying_over_a_longer_file_leaves_only_the_copy) {
  char *copied;

  WriteWholeFile(CONFIG_COPY_PATH, "an old file, longer than the one copied over it\n");
  WriteWholeFile(CONFIG_TEST_PATH, "mute = on\n");
  ASSERT_EQ(1, ConfigCopyFile(CONFIG_TEST_PATH, CONFIG_COPY_PATH));
  copied = ReadWholeFile(CONFIG_COPY_PATH);
  ASSERT_STREQ("mute = on\n", copied);
  SDL_free(copied);
}
