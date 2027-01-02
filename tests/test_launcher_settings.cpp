#include "utest.h"
#include <SDL2/SDL.h>
#include "launcher/settings_file.h"
#include "test_files.h"
#include "on_off_settings.h"

#define LAUNCHER_SETTINGS_PATH "build/test_launcher_settings.cfg"
#define LAUNCHER_SETTINGS_EXAMPLE_PATH "build/test_launcher_settings.example.cfg"

UTEST(launcher_settings, reads_a_settings_file) {
  pc_settings s, defaults;

  SettingsReset(&defaults);
  WriteWholeFile(LAUNCHER_SETTINGS_PATH, "# comment\nspeed_display = on\n");
  ASSERT_EQ(1, ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &s));
  ASSERT_EQ(1, s.speed_display);
  ASSERT_EQ(defaults.skip_loading_screen, s.skip_loading_screen); /* not in the file */
}

UTEST(launcher_settings, uses_the_defaults_without_a_settings_file) {
  pc_settings s, defaults;

  SettingsReset(&defaults);
  remove(LAUNCHER_SETTINGS_PATH);
  s.speed_display = !defaults.speed_display;
  ASSERT_EQ(0, ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &s));
  ASSERT_TRUE(AreSettingsEqual(&defaults, &s));
}

/* whether result, a settings file's new text, is expected; frees it */
static int IsText(char *result, const char *expected) {
  int same;

  same = strcmp(result, expected) == 0;
  if (!same) { printf("got \"%s\"\n", result); }
  SDL_free(result);
  return same;
}

static int SetLineGives(const char *text, const char *name, const char *value,
  const char *expected) {
  return IsText(SetSettingLine(text, name, value), expected);
}

UTEST(launcher_settings, set_changes_a_settings_line_and_keeps_the_rest) {
  ASSERT_TRUE(SetLineGives("# speed\nspeed_display = off\nreplay_speed = 1\n",
    "speed_display", "on",
    "# speed\nspeed_display = on\nreplay_speed = 1\n"));
}

UTEST(launcher_settings, set_adds_a_line_for_a_setting_not_in_the_file) {
  ASSERT_TRUE(SetLineGives("# settings\nreplay_speed = 1\n", "boot_level", "tide_ruins",
    "# settings\nreplay_speed = 1\nboot_level = tide_ruins\n"));
}

UTEST(launcher_settings, set_ends_an_unfinished_last_line_before_adding_one) {
  ASSERT_TRUE(SetLineGives("replay_speed = 1", "boot_level", "tide_ruins",
    "replay_speed = 1\nboot_level = tide_ruins\n"));
}

UTEST(launcher_settings, set_adds_a_line_to_an_empty_file) {
  ASSERT_TRUE(SetLineGives("", "boot_level", "tide_ruins", "boot_level = tide_ruins\n"));
}

/* the game reads the last line for a setting, so a save that changed only the first would be lost */
UTEST(launcher_settings, set_changes_every_line_for_a_setting_in_the_file_twice) {
  ASSERT_TRUE(SetLineGives("speed_display = off\nreplay_speed = 1\nspeed_display = off\n",
    "speed_display", "on",
    "speed_display = on\nreplay_speed = 1\nspeed_display = on\n"));
}

UTEST(launcher_settings, set_leaves_commented_out_lines) {
  ASSERT_TRUE(SetLineGives("# boot_level = mossy_creek\n", "boot_level", "tide_ruins",
    "# boot_level = mossy_creek\nboot_level = tide_ruins\n"));
}

UTEST(launcher_settings, set_keeps_windows_line_endings) {
  ASSERT_TRUE(SetLineGives("# speed\r\nspeed_display = off\r\n", "replay_speed", "4",
    "# speed\r\nspeed_display = off\r\nreplay_speed = 4\r\n"));
}

UTEST(launcher_settings, set_leaves_a_line_already_set_to_the_value) {
  ASSERT_TRUE(SetLineGives("Speed_Display = ON\n", "speed_display", "on",
    "Speed_Display = ON\n"));
}

UTEST(launcher_settings, save_keeps_the_settings_files_other_lines) {
  pc_settings s;
  char *text;

  WriteWholeFile(LAUNCHER_SETTINGS_PATH,
    "# mine\nspeed_display = off\nfavourite = crash\n");
  SettingsReset(&s);
  s.speed_display = 1;
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s));
  text = ReadWholeFile(LAUNCHER_SETTINGS_PATH);
  ASSERT_TRUE(text != 0);
  ASSERT_TRUE(strstr(text, "# mine\n") == text);
  ASSERT_TRUE(strstr(text, "\nfavourite = crash\n") != 0);
  SDL_free(text);
}

UTEST(launcher_settings, save_starts_from_the_example_without_a_settings_file) {
  pc_settings s;
  char *text;

  remove(LAUNCHER_SETTINGS_PATH);
  WriteWholeFile(LAUNCHER_SETTINGS_EXAMPLE_PATH, "# example\nspeed_display = off\n");
  SettingsReset(&s);
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH,
    LAUNCHER_SETTINGS_EXAMPLE_PATH, &s));
  text = ReadWholeFile(LAUNCHER_SETTINGS_PATH);
  ASSERT_TRUE(text != 0);
  ASSERT_TRUE(strstr(text, "# example\nspeed_display = off\n") == text);
  SDL_free(text);
}

UTEST(launcher_settings, saved_settings_read_back_the_same) {
  pc_settings s, read;

  remove(LAUNCHER_SETTINGS_PATH);
  SettingsReset(&s);
  s.skip_loading_screen = 1;
  s.loading_screen_min_ms = 500;
  s.skip_splash_screens = 1;
  s.fix_model_draw_order = 1;
  s.replay_inputs = 1;
  s.replay_speed = 0;
  s.frame_rate = 144;
  s.fps_display = 1;
  s.spin_display = 1;
  s.box_display = 1;
  s.fullscreen = 1;
  s.widescreen = 0;
  s.memory_card = 1;
  s.gemless_saving = 1;
  s.mute = 1;
  s.spin_ledge_jump = 0;
  s.double_jump = 0;
  s.hyper_spin = 0;
  s.slide = 0;
  s.shadow_outline = 1;
  s.first_person = 1;
  s.show_snout = 0;
  s.third_person = 1;
  s.look_sensitivity = 8;
  s.two_players = 1;
  s.friendly_fire = 0;
  s.death_proof_gems = 1;
  StandInParseModel("PinSV@08", &s.models[1]);
  strcpy(s.boot_level, "tide_ruins");
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s));
  ASSERT_EQ(1, ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &read));
  ASSERT_TRUE(AreSettingsEqual(&s, &read));
  ASSERT_EQ(144u, read.frame_rate);
  ASSERT_EQ(1, read.fps_display);
  ASSERT_EQ(1, read.spin_display);
  ASSERT_EQ(1, read.box_display);
  ASSERT_EQ(1, read.fullscreen);
  ASSERT_EQ(0, read.widescreen);
  ASSERT_EQ(1, read.memory_card);
  ASSERT_EQ(1, read.gemless_saving);
  ASSERT_EQ(1, read.mute);
  ASSERT_EQ(0, read.spin_ledge_jump);
  ASSERT_EQ(0, read.double_jump);
  ASSERT_EQ(0, read.hyper_spin);
  ASSERT_EQ(0, read.slide);
  ASSERT_EQ(1, read.shadow_outline);
  ASSERT_EQ(0, read.show_snout);
  ASSERT_EQ(1, read.third_person);
  ASSERT_EQ(1, read.two_players);
  ASSERT_EQ(0, read.friendly_fire);
  ASSERT_EQ(1, read.death_proof_gems);
  ASSERT_TRUE(StandInIsCrash(&read.models[0]));
  ASSERT_STREQ("PinSV", read.models[1].anim);
  ASSERT_EQ(0x8u, read.models[1].lid);
}

UTEST(launcher_settings, time_trials_turned_on_reads_back_on) {
  pc_settings s, read;

  remove(LAUNCHER_SETTINGS_PATH);
  SettingsReset(&s);
  s.time_trials = 1;
  SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s);
  ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &read);
  ASSERT_EQ(1, read.time_trials);
}

UTEST(launcher_settings, last_one_standing_turned_off_reads_back_off) {
  pc_settings s, read;

  remove(LAUNCHER_SETTINGS_PATH);
  SettingsReset(&s);
  s.last_one_standing = 0;
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s));
  ASSERT_EQ(1, ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &read));
  ASSERT_EQ(0, read.last_one_standing);
}

UTEST(launcher_settings, show_replay_label_turned_off_reads_back_off) {
  pc_settings s, read;

  remove(LAUNCHER_SETTINGS_PATH);
  SettingsReset(&s);
  s.show_replay_label = 0;
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s));
  ASSERT_EQ(1, ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &read));
  ASSERT_EQ(0, read.show_replay_label);
}

UTEST(launcher_settings, a_players_model_is_saved_as_its_setting) {
  pc_settings s;
  char *text;

  WriteWholeFile(LAUNCHER_SETTINGS_PATH, "p1_model = crash\n");
  ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &s);
  StandInParseModel("BD10V@09", &s.models[0]);
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s));
  text = ReadWholeFile(LAUNCHER_SETTINGS_PATH);
  ASSERT_TRUE(text != 0);
  ASSERT_TRUE(strstr(text, "p1_model = BD10V@09\n") != 0);
  ASSERT_TRUE(strstr(text, "p2_model = crash\n") != 0);
  SDL_free(text);
}

UTEST(launcher_settings, settings_with_a_different_model_differ) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  StandInParseModel("BD10V@09", &b.models[1]);
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, settings_with_a_different_model_for_player_1_differ) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  StandInParseModel("BD10V@09", &b.models[0]);
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

static int CommentOutGives(const char *text, const char *name, const char *expected) {
  return IsText(CommentOutSettingLine(text, name), expected);
}

UTEST(launcher_settings, comment_out_comments_out_a_settings_line) {
  ASSERT_TRUE(CommentOutGives("replay_speed = 1\nboot_level = tide_ruins\n", "boot_level",
    "replay_speed = 1\n# boot_level = tide_ruins\n"));
}

UTEST(launcher_settings, comment_out_keeps_windows_line_ends) {
  ASSERT_TRUE(CommentOutGives(
    "boot_level = tide_ruins\r\nreplay_speed = 1\r\n", "boot_level",
    "# boot_level = tide_ruins\r\nreplay_speed = 1\r\n"));
}

UTEST(launcher_settings, comment_out_leaves_a_file_without_the_setting) {
  ASSERT_TRUE(CommentOutGives(
    "# boot_level = tide_ruins\nreplay_speed = 1\n", "boot_level",
    "# boot_level = tide_ruins\nreplay_speed = 1\n"));
}

UTEST(launcher_settings, saving_the_title_screen_comments_out_boot_level) {
  pc_settings s;
  char *text;

  WriteWholeFile(LAUNCHER_SETTINGS_PATH, "boot_level = tide_ruins\n");
  ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &s);
  s.boot_level[0] = 0;
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s));
  text = ReadWholeFile(LAUNCHER_SETTINGS_PATH);
  ASSERT_TRUE(text != 0);
  ASSERT_TRUE(strstr(text, "# boot_level = tide_ruins\n") == text);
  SDL_free(text);
}

UTEST(launcher_settings, settings_differing_in_a_number_arent_equal) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  b.replay_speed = 4;
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, settings_that_differ_only_in_an_on_off_setting_arent_equal) {
  pc_settings a, b;
  int i;

  for (i = 0; i < ON_OFF_SETTING_COUNT; i++) {
    SettingsReset(&a);
    SettingsReset(&b);
    b.*on_off_settings[i].flag = !(a.*on_off_settings[i].flag);
    EXPECT_FALSE_MSG(AreSettingsEqual(&a, &b), on_off_settings[i].name);
  }
}

UTEST(launcher_settings, settings_differing_in_loading_screen_min_ms_arent_equal) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  b.loading_screen_min_ms = a.loading_screen_min_ms + 1;
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, settings_differing_in_frame_rate_arent_equal) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  b.frame_rate = 120;
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, settings_differing_in_look_sensitivity_arent_equal) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  b.look_sensitivity = 9;
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, settings_differing_in_boot_level_arent_equal) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  strcpy(b.boot_level, "tide_ruins");
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, equal_settings_ignore_whats_after_boot_levels_end) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  /* a held a longer name first, so the bytes after its NUL differ from b's */
  strcpy(a.boot_level, "mossy_creek");
  strcpy(a.boot_level, "tide");
  strcpy(b.boot_level, "tide");
  ASSERT_TRUE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, every_colour_setting_saved_reads_back) {
  pc_settings s, read;
  int i;

  remove(LAUNCHER_SETTINGS_PATH);
  SettingsReset(&s);
  for (i=0;i<SETTINGS_COLOR_COUNT;i++)
    *SettingsColor(&s, i) = 0x010101 * (i + 1); /* a different colour for each */
  ASSERT_EQ(1, SaveSettingsFile(LAUNCHER_SETTINGS_PATH, "no_such_example.cfg", &s));
  ASSERT_EQ(1, ReadSettingsFile(LAUNCHER_SETTINGS_PATH, &read));
  for (i=0;i<SETTINGS_COLOR_COUNT;i++)
    ASSERT_EQ(SettingsColorValue(&s, i), SettingsColorValue(&read, i));
}

UTEST(launcher_settings, settings_that_differ_only_in_player_ones_fur_arent_equal) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  b.outfits[0].fur = 0x00FF00;
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, settings_that_differ_only_in_player_twos_shorts_arent_equal) {
  pc_settings a, b;

  SettingsReset(&a);
  SettingsReset(&b);
  b.outfits[1].shorts = 0x00FF00;
  ASSERT_FALSE(AreSettingsEqual(&a, &b));
}

UTEST(launcher_settings, settings_as_they_were_saved_dont_need_saving) {
  pc_settings now, saved, failed;

  SettingsReset(&now);
  saved = failed = now;
  ASSERT_FALSE(SettingsNeedSaving(&now, &saved, &failed));
}

UTEST(launcher_settings, a_changed_setting_needs_saving) {
  pc_settings now, saved, failed;

  SettingsReset(&saved);
  failed = saved;
  now = saved;
  now.mute = !saved.mute;
  ASSERT_TRUE(SettingsNeedSaving(&now, &saved, &failed));
}

UTEST(launcher_settings, settings_that_just_failed_to_save_dont_need_saving) {
  pc_settings now, saved, failed;

  SettingsReset(&saved);
  now = saved;
  now.mute = !saved.mute;
  failed = now;
  ASSERT_FALSE(SettingsNeedSaving(&now, &saved, &failed));
}

UTEST(launcher_settings, settings_changed_after_a_failed_save_need_saving) {
  pc_settings now, saved, failed;

  SettingsReset(&saved);
  failed = saved;
  failed.mute = !saved.mute;
  now = failed;
  now.fps_display = !failed.fps_display;
  ASSERT_TRUE(SettingsNeedSaving(&now, &saved, &failed));
}

UTEST(launcher_settings, saved_settings_dont_need_saving_after_other_settings_failed_to) {
  pc_settings now, saved, failed;

  SettingsReset(&saved);
  now = saved;
  failed = saved;
  failed.mute = !saved.mute;
  ASSERT_FALSE(SettingsNeedSaving(&now, &saved, &failed));
}

UTEST(launcher_settings, turning_first_person_on_turns_third_person_off) {
  pc_settings s;

  SettingsReset(&s);
  s.third_person = 1;
  ToggleFirstPerson(&s);
  ASSERT_EQ(1, s.first_person);
  ASSERT_EQ(0, s.third_person);
}

UTEST(launcher_settings, turning_third_person_on_turns_first_person_off) {
  pc_settings s;

  SettingsReset(&s);
  s.first_person = 1;
  ToggleThirdPerson(&s);
  ASSERT_EQ(1, s.third_person);
  ASSERT_EQ(0, s.first_person);
}

UTEST(launcher_settings, turning_first_person_off_leaves_third_person_off) {
  pc_settings s;

  SettingsReset(&s);
  s.first_person = 1;
  ToggleFirstPerson(&s);
  ASSERT_EQ(0, s.first_person);
  ASSERT_EQ(0, s.third_person);
}

UTEST(launcher_settings, turning_couch_coop_on_turns_first_person_off) {
  pc_settings s;

  SettingsReset(&s);
  s.first_person = 1;
  ToggleCouchCoop(&s);
  ASSERT_EQ(1, s.two_players);
  ASSERT_EQ(0, s.first_person);
}

UTEST(launcher_settings, turning_couch_coop_on_turns_third_person_off) {
  pc_settings s;

  SettingsReset(&s);
  s.third_person = 1;
  ToggleCouchCoop(&s);
  ASSERT_EQ(1, s.two_players);
  ASSERT_EQ(0, s.third_person);
}

UTEST(launcher_settings, turning_third_person_off_leaves_first_person_off) {
  pc_settings s;

  SettingsReset(&s);
  s.third_person = 1;
  ToggleThirdPerson(&s);
  ASSERT_EQ(0, s.third_person);
  ASSERT_EQ(0, s.first_person);
}

UTEST(launcher_settings, turning_couch_coop_off_leaves_first_person_on) {
  pc_settings s;

  SettingsReset(&s);
  s.two_players = 1;
  s.first_person = 1;
  ToggleCouchCoop(&s);
  ASSERT_EQ(0, s.two_players);
  ASSERT_EQ(1, s.first_person);
}

UTEST(launcher_settings, stepping_up_adds_one) {
  ASSERT_EQ(61u, StepSetting(60, 1, 30, 240));
}

UTEST(launcher_settings, stepping_down_takes_one) {
  ASSERT_EQ(59u, StepSetting(60, -1, 30, 240));
}

UTEST(launcher_settings, stepping_up_at_the_max_stays_at_the_max) {
  ASSERT_EQ(240u, StepSetting(240, 1, 30, 240));
}

UTEST(launcher_settings, stepping_down_at_the_min_stays_at_the_min) {
  ASSERT_EQ(30u, StepSetting(30, -1, 30, 240));
}

UTEST(launcher_settings, stepping_down_at_zero_stays_at_zero) {
  ASSERT_EQ(0u, StepSetting(0, -1, 0, 10));
}

UTEST(launcher_settings, stepping_from_above_the_max_gives_the_max) {
  ASSERT_EQ(240u, StepSetting(1000, 1, 30, 240));
}

UTEST(launcher_settings, stepping_from_below_the_min_gives_the_min) {
  ASSERT_EQ(30u, StepSetting(5, -1, 30, 240));
}

UTEST(launcher_settings, stepping_up_from_the_largest_number_gives_the_max) {
  ASSERT_EQ(240u, StepSetting(UINT32_MAX, 1, 30, 240));
}
