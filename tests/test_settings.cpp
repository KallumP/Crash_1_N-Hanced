#include <stddef.h>
#include <SDL2/SDL.h>
#include "utest.h"
#include "pc/settings.h"
#include "pc/config.h"
#include "launcher/settings_file.h"
#include "test_files.h"
#include "on_off_settings.h"

/* the flag in s for on_off_settings[index] */
static int *OnOffSetting(pc_settings *s, int index) {
  return &(s->*on_off_settings[index].flag);
}

/* SettingsParseLine's result for "name = value" */
static int ParseSetting(const char *name, const char *value, pc_settings *s) {
  char line[128];

  snprintf(line, sizeof(line), "%s = %s", name, value);
  return SettingsParseLine(line, s);
}

UTEST(settings, on_off_settings_take_on) {
  pc_settings s;
  int i;

  for (i = 0; i < ON_OFF_SETTING_COUNT; i++) {
    SettingsReset(&s);
    *OnOffSetting(&s, i) = 0;
    EXPECT_EQ_MSG(1, ParseSetting(on_off_settings[i].name, "on", &s),
      on_off_settings[i].name);
    EXPECT_EQ_MSG(1, *OnOffSetting(&s, i), on_off_settings[i].name);
  }
}

UTEST(settings, on_off_settings_take_off) {
  pc_settings s;
  int i;

  for (i = 0; i < ON_OFF_SETTING_COUNT; i++) {
    SettingsReset(&s);
    *OnOffSetting(&s, i) = 1;
    EXPECT_EQ_MSG(1, ParseSetting(on_off_settings[i].name, "off", &s),
      on_off_settings[i].name);
    EXPECT_EQ_MSG(0, *OnOffSetting(&s, i), on_off_settings[i].name);
  }
}

UTEST(settings, on_off_settings_reject_other_values) {
  static const char *other_values[] = { "maybe", "yes", "1" };
  pc_settings s;
  int i, j, before;

  for (i = 0; i < ON_OFF_SETTING_COUNT; i++) {
    SettingsReset(&s);
    before = *OnOffSetting(&s, i);
    for (j = 0; j < sizeof(other_values)/sizeof(other_values[0]); j++) {
      EXPECT_EQ_MSG(-1, ParseSetting(on_off_settings[i].name, other_values[j], &s),
        on_off_settings[i].name);
    }
    EXPECT_EQ_MSG(before, *OnOffSetting(&s, i), on_off_settings[i].name);
  }
}

UTEST(settings, names_and_on_off_are_case_insensitive) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("Skip_Loading_Screen = ON", &s));
  ASSERT_EQ(1, s.skip_loading_screen);
}

UTEST(settings, loading_screen_min_ms_can_be_as_low_as_0) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("loading_screen_min_ms = 0", &s));
  ASSERT_EQ(0u, s.loading_screen_min_ms);
}

UTEST(settings, loading_screen_min_ms_can_be_as_high_as_60000) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("loading_screen_min_ms = 60000", &s));
  ASSERT_EQ(60000u, s.loading_screen_min_ms);
}

UTEST(settings, loading_screen_min_ms_rejects_60001) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("loading_screen_min_ms = 60001", &s));
  ASSERT_EQ(1000u, s.loading_screen_min_ms);
}

UTEST(settings, loading_screen_min_ms_rejects_a_negative_number) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("loading_screen_min_ms = -5", &s));
  ASSERT_EQ(1000u, s.loading_screen_min_ms);
}

UTEST(settings, loading_screen_min_ms_rejects_a_word) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("loading_screen_min_ms = abc", &s));
  ASSERT_EQ(1000u, s.loading_screen_min_ms);
}

UTEST(settings, loading_screen_min_ms_rejects_a_number_with_letters_after_it) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("loading_screen_min_ms = 12abc", &s));
  ASSERT_EQ(1000u, s.loading_screen_min_ms);
}

UTEST(settings, loading_screen_min_ms_rejects_a_number_too_big_to_read) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("loading_screen_min_ms = 99999999999", &s));
  ASSERT_EQ(1000u, s.loading_screen_min_ms);
}

UTEST(settings, unknown_name_is_invalid) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("no_such_setting = on", &s));
}

#define SETTINGS_TEST_PATH "build/test_settings.cfg"

UTEST(settings, load_missing_file_keeps_defaults) {
  pc_settings defaults;

  SettingsReset(&defaults);
  SettingsReset(&game_settings);
  remove(SETTINGS_TEST_PATH);
  ASSERT_EQ(-1, SettingsLoad(SETTINGS_TEST_PATH));
  ASSERT_TRUE(AreSettingsEqual(&defaults, &game_settings));
}

UTEST(settings, load_applies_each_setting) {
  SettingsReset(&game_settings);
  WriteWholeFile(SETTINGS_TEST_PATH,
    "# settings\r\nskip_loading_screen = on\r\nloading_screen_min_ms = 750\r\n");
  ASSERT_EQ(2, SettingsLoad(SETTINGS_TEST_PATH));
  ASSERT_EQ(1, game_settings.skip_loading_screen);
  ASSERT_EQ(750u, game_settings.loading_screen_min_ms);
  SettingsReset(&game_settings);
}

UTEST(settings, load_skips_invalid_lines) {
  pc_settings defaults;

  SettingsReset(&defaults);
  SettingsReset(&game_settings);
  WriteWholeFile(SETTINGS_TEST_PATH,
    "no_such_setting = on\nloading_screen_min_ms = lots\nskip_loading_screen = on\n");
  ASSERT_EQ(1, SettingsLoad(SETTINGS_TEST_PATH));
  ASSERT_EQ(1, game_settings.skip_loading_screen);
  ASSERT_EQ(defaults.loading_screen_min_ms, game_settings.loading_screen_min_ms);
  SettingsReset(&game_settings);
}

/* give s values no settings line can (boot_level aside), so matching after a load proves each was read */
static void SetValuesNoLineCanGive(pc_settings *s) {
  memset(s, 0x55, sizeof(*s));
  s->boot_level[0] = 0;
}

/* the example file documents the defaults, so it must match them */
UTEST(settings, example_settings_file_matches_defaults) {
  pc_settings defaults;

  SettingsReset(&defaults);
  SetValuesNoLineCanGive(&game_settings);
  /* run from the project root */
  ASSERT_NE(-1, SettingsLoad("settings.example.cfg"));
  ASSERT_TRUE(AreSettingsEqual(&defaults, &game_settings));
  SettingsReset(&game_settings);
}

UTEST(settings, every_line_of_the_example_file_is_read_whole) {
  char line[CONFIG_LINE_SIZE];
  FILE *file;

  file = fopen("settings.example.cfg", "rb");
  ASSERT_TRUE(file != NULL);
  while (fgets(line, sizeof(line), file)) {
    EXPECT_TRUE_MSG(strchr(line, '\n') != NULL, line);
  }
  fclose(file);
}

UTEST(settings, the_loading_screen_shows_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(0, s.skip_loading_screen);
}

UTEST(settings, spin_ledge_jump_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.spin_ledge_jump);
}

UTEST(settings, double_jump_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.double_jump);
}

UTEST(settings, hyper_spin_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.hyper_spin);
}

UTEST(settings, slide_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.slide);
}

UTEST(settings, shadow_outline_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.shadow_outline);
}

UTEST(settings, friendly_fire_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.friendly_fire);
}

UTEST(settings, last_one_standing_is_on_by_default) {
  pc_settings s;

  memset(&s, 0, sizeof(s));
  SettingsReset(&s);
  ASSERT_EQ(1, s.last_one_standing);
}

UTEST(settings, death_proof_gems_is_off_by_default) {
  pc_settings s;

  memset(&s, 0xff, sizeof(s));
  SettingsReset(&s);
  ASSERT_EQ(0, s.death_proof_gems);
}

UTEST(settings, time_trials_is_off_by_default) {
  pc_settings s;

  memset(&s, 0xff, sizeof(s));
  SettingsReset(&s);
  ASSERT_EQ(0, s.time_trials);
}

UTEST(settings, first_person_is_off_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(0, s.first_person);
}

UTEST(settings, third_person_is_off_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(0, s.third_person);
}

UTEST(settings, show_snout_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.show_snout);
}

UTEST(settings, show_replay_label_is_on_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, s.show_replay_label);
}

UTEST(settings, widescreen_is_on_by_default) {
  pc_settings s;

  memset(&s, 0, sizeof(s));
  SettingsReset(&s);
  ASSERT_EQ(1, s.widescreen);
}

UTEST(settings, one_player_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(0, s.two_players);
}

UTEST(settings, boot_level_takes_a_level_name) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("boot_level = beach_copy-2", &s));
  ASSERT_STREQ("beach_copy-2", s.boot_level);
}

UTEST(settings, boot_level_rejects_a_name_that_goes_up_a_folder) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("boot_level = ../streams/s0000009", &s));
  ASSERT_STREQ("", s.boot_level);
}

UTEST(settings, boot_level_rejects_a_name_with_a_slash) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("boot_level = a/b", &s));
  ASSERT_STREQ("", s.boot_level);
}

UTEST(settings, boot_level_rejects_a_name_with_a_dot) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("boot_level = a.nsd", &s));
  ASSERT_STREQ("", s.boot_level);
}

UTEST(settings, boot_level_rejects_a_name_of_33_letters) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("boot_level = abcdefghijabcdefghijabcdefghijabc", &s));
  ASSERT_STREQ("", s.boot_level);
}

UTEST(settings, frame_rate_can_be_as_low_as_30) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("frame_rate = 30", &s));
  ASSERT_EQ(30u, s.frame_rate);
}

UTEST(settings, frame_rate_can_be_as_high_as_240) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("frame_rate = 240", &s));
  ASSERT_EQ(240u, s.frame_rate);
}

UTEST(settings, frame_rate_rejects_29) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("frame_rate = 29", &s));
  ASSERT_EQ(60u, s.frame_rate);
}

UTEST(settings, frame_rate_rejects_241) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("frame_rate = 241", &s));
  ASSERT_EQ(60u, s.frame_rate);
}

UTEST(settings, frame_rate_rejects_a_word) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("frame_rate = fast", &s));
  ASSERT_EQ(60u, s.frame_rate);
}

UTEST(settings, look_sensitivity_is_5_by_default) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(5u, s.look_sensitivity);
}

UTEST(settings, look_sensitivity_can_be_as_low_as_1) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("look_sensitivity = 1", &s));
  ASSERT_EQ(1u, s.look_sensitivity);
}

UTEST(settings, look_sensitivity_can_be_as_high_as_10) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("look_sensitivity = 10", &s));
  ASSERT_EQ(10u, s.look_sensitivity);
}

UTEST(settings, look_sensitivity_rejects_0) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("look_sensitivity = 0", &s));
  ASSERT_EQ(5u, s.look_sensitivity);
}

UTEST(settings, look_sensitivity_rejects_11) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("look_sensitivity = 11", &s));
  ASSERT_EQ(5u, s.look_sensitivity);
}

UTEST(settings, replay_speed_can_be_as_low_as_0) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("replay_speed = 0", &s));
  ASSERT_EQ(0u, s.replay_speed);
}

UTEST(settings, replay_speed_can_be_as_high_as_16) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, SettingsParseLine("replay_speed = 16", &s));
  ASSERT_EQ(16u, s.replay_speed);
}

UTEST(settings, replay_speed_rejects_17) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("replay_speed = 17", &s));
  ASSERT_EQ(1u, s.replay_speed);
}

UTEST(settings, replay_speed_rejects_a_word) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, SettingsParseLine("replay_speed = fast", &s));
  ASSERT_EQ(1u, s.replay_speed);
}

UTEST(settings, the_memory_card_is_off_unless_its_turned_on) {
  pc_settings s;

  s.memory_card = 1;
  SettingsReset(&s);
  ASSERT_EQ(0, s.memory_card);
}

UTEST(settings, gemless_saving_is_off_unless_its_turned_on) {
  pc_settings s;

  s.gemless_saving = 1;
  SettingsReset(&s);
  ASSERT_EQ(0, s.gemless_saving);
}

UTEST(settings, mute_is_off_unless_its_turned_on) {
  pc_settings s;

  s.mute = 1;
  SettingsReset(&s);
  ASSERT_EQ(0, s.mute);
}

/* the settings that are a colour, and where each is kept */
static const struct {
  const char *name;
  size_t offset;
  uint32_t by_default;
} color_settings[] = {
  { "p1_fur_color",    offsetof(pc_settings, outfits[0].fur),    CRASH_FUR_COLOR },
  { "p1_belly_color",  offsetof(pc_settings, outfits[0].belly),  CRASH_BELLY_COLOR },
  { "p1_hair_color",   offsetof(pc_settings, outfits[0].hair),   CRASH_HAIR_COLOR },
  { "p1_shorts_color", offsetof(pc_settings, outfits[0].shorts), CRASH_SHORTS_COLOR },
  { "p1_shoes_color",  offsetof(pc_settings, outfits[0].shoes),  CRASH_SHOES_COLOR },
  { "p2_fur_color",    offsetof(pc_settings, outfits[1].fur),    SKUNK_FUR_COLOR },
  { "p2_belly_color",  offsetof(pc_settings, outfits[1].belly),  SKUNK_BELLY_COLOR },
  { "p2_hair_color",   offsetof(pc_settings, outfits[1].hair),   SKUNK_HAIR_COLOR },
  { "p2_shorts_color", offsetof(pc_settings, outfits[1].shorts), SKUNK_SHORTS_COLOR },
  { "p2_shoes_color",  offsetof(pc_settings, outfits[1].shoes),  SKUNK_SHOES_COLOR },
};

#define COLOR_SETTING_COUNT (int)(sizeof(color_settings)/sizeof(color_settings[0]))

static uint32_t *ColorSetting(pc_settings *s, int index) {
  char *settings = reinterpret_cast<char*>(s);

  return reinterpret_cast<uint32_t*>(settings + color_settings[index].offset);
}

UTEST(settings, player_one_is_crashs_own_colours_and_player_two_his_own_by_default) {
  pc_settings s;
  int i;

  SettingsReset(&s);
  for (i=0;i<COLOR_SETTING_COUNT;i++)
    ASSERT_EQ(color_settings[i].by_default, *ColorSetting(&s, i));
}

UTEST(settings, colour_settings_take_six_hex_digits_as_red_green_blue) {
  pc_settings s;
  int i;

  for (i=0;i<COLOR_SETTING_COUNT;i++) {
    SettingsReset(&s);
    ASSERT_EQ(1, ParseSetting(color_settings[i].name, "1a2B3c", &s));
    ASSERT_EQ((uint32_t)0x1A2B3C, *ColorSetting(&s, i));
  }
}

UTEST(settings, a_colour_with_no_digits_is_invalid) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, ParseSetting("p1_fur_color", "", &s));
  ASSERT_EQ((uint32_t)CRASH_FUR_COLOR, s.outfits[0].fur);
}

UTEST(settings, a_colour_of_three_digits_is_invalid) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, ParseSetting("p1_fur_color", "fff", &s));
  ASSERT_EQ((uint32_t)CRASH_FUR_COLOR, s.outfits[0].fur);
}

UTEST(settings, a_colour_of_seven_digits_is_invalid) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, ParseSetting("p1_fur_color", "1a2b3c4", &s));
  ASSERT_EQ((uint32_t)CRASH_FUR_COLOR, s.outfits[0].fur);
}

UTEST(settings, a_colour_with_a_digit_that_isnt_hex_is_invalid) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, ParseSetting("p1_fur_color", "1a2b3g", &s));
  ASSERT_EQ((uint32_t)CRASH_FUR_COLOR, s.outfits[0].fur);
}

UTEST(settings, a_colour_for_a_player_there_isnt_is_invalid) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, ParseSetting("p3_fur_color", "00ff00", &s));
}

UTEST(settings, a_colour_for_a_part_there_isnt_is_invalid) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(-1, ParseSetting("p1_eyes_color", "00ff00", &s));
}

UTEST(settings, colour_setting_names_are_case_insensitive) {
  pc_settings s;

  SettingsReset(&s);
  ASSERT_EQ(1, ParseSetting("P2_Fur_Color", "00ff00", &s));
  ASSERT_EQ((uint32_t)0x00FF00, s.outfits[1].fur);
}

UTEST(settings, player_two_starts_as_the_skunk) {
  crash_outfit two = SettingsDefaultOutfit(1);

  ASSERT_TRUE(OutfitsEqual(&two, &outfit_presets[OUTFIT_PRESET_SKUNK].outfit));
}

#define TEST_RECORDED_SETTINGS "build/test_recording.settings"

UTEST(settings, a_replay_plays_with_its_recordings_settings) {
  WriteWholeFile(TEST_RECORDED_SETTINGS,
    "two_players = on\nspin_ledge_jump = off\nboot_level = my_level\n");
  SettingsReset(&game_settings);
  ASSERT_EQ(1, SettingsLoadRecorded(TEST_RECORDED_SETTINGS));
  ASSERT_EQ(1, game_settings.two_players);
  ASSERT_EQ(0, game_settings.spin_ledge_jump);
  ASSERT_STREQ("my_level", game_settings.boot_level);
  SettingsReset(&game_settings);
}

UTEST(settings, settings_a_recording_left_out_are_the_defaults_in_its_replay) {
  WriteWholeFile(TEST_RECORDED_SETTINGS, "two_players = on\n");
  SettingsReset(&game_settings);
  game_settings.skip_splash_screens = 0;
  ASSERT_EQ(1, SettingsLoadRecorded(TEST_RECORDED_SETTINGS));
  ASSERT_EQ(1, game_settings.skip_splash_screens);
  SettingsReset(&game_settings);
}

UTEST(settings, a_replay_keeps_the_players_own_way_of_watching_it) {
  WriteWholeFile(TEST_RECORDED_SETTINGS,
    "replay_inputs = off\nreplay_speed = 1\nframe_rate = 60\nfullscreen = off\n"
    "widescreen = on\nmute = off\n");
  SettingsReset(&game_settings);
  game_settings.replay_inputs = 1;
  game_settings.replay_speed = 8;
  game_settings.frame_rate = 144;
  game_settings.fullscreen = 1;
  game_settings.widescreen = 0;
  game_settings.mute = 1;
  ASSERT_EQ(1, SettingsLoadRecorded(TEST_RECORDED_SETTINGS));
  ASSERT_EQ(1, game_settings.replay_inputs);
  ASSERT_EQ(8u, game_settings.replay_speed);
  ASSERT_EQ(144u, game_settings.frame_rate);
  ASSERT_EQ(1, game_settings.fullscreen);
  ASSERT_EQ(0, game_settings.widescreen);
  ASSERT_EQ(1, game_settings.mute);
  SettingsReset(&game_settings);
}

UTEST(settings, a_replay_without_its_settings_file_keeps_the_players_own) {
  remove("build/no_such_recording.settings");
  SettingsReset(&game_settings);
  game_settings.two_players = 1;
  ASSERT_EQ(0, SettingsLoadRecorded("build/no_such_recording.settings"));
  ASSERT_EQ(1, game_settings.two_players);
  SettingsReset(&game_settings);
}

UTEST(settings, a_replay_keeps_the_players_own_hud_displays) {
  WriteWholeFile(TEST_RECORDED_SETTINGS,
    "fps_display = off\nspeed_display = off\nspin_display = off\nbox_display = off\n");
  SettingsReset(&game_settings);
  game_settings.fps_display = 1;
  game_settings.speed_display = 1;
  game_settings.spin_display = 1;
  game_settings.box_display = 1;
  ASSERT_EQ(1, SettingsLoadRecorded(TEST_RECORDED_SETTINGS));
  ASSERT_EQ(1, game_settings.fps_display);
  ASSERT_EQ(1, game_settings.speed_display);
  ASSERT_EQ(1, game_settings.spin_display);
  ASSERT_EQ(1, game_settings.box_display);
  SettingsReset(&game_settings);
}

UTEST(settings, a_replay_keeps_the_players_own_replay_label) {
  WriteWholeFile(TEST_RECORDED_SETTINGS, "show_replay_label = on\n");
  SettingsReset(&game_settings);
  game_settings.show_replay_label = 0;
  ASSERT_EQ(1, SettingsLoadRecorded(TEST_RECORDED_SETTINGS));
  ASSERT_EQ(0, game_settings.show_replay_label);
  SettingsReset(&game_settings);
}

UTEST(settings, a_replay_of_a_recording_kept_with_no_settings_file_plays_with_the_defaults) {
  pc_settings defaults;

  WriteWholeFile(TEST_RECORDED_SETTINGS, "");
  SettingsReset(&defaults);
  SettingsReset(&game_settings);
  game_settings.two_players = 1;
  ASSERT_EQ(1, SettingsLoadRecorded(TEST_RECORDED_SETTINGS));
  ASSERT_EQ(defaults.two_players, game_settings.two_players);
  SettingsReset(&game_settings);
}

UTEST(settings, a_replay_plays_with_the_settings_its_recording_kept) {
  WriteWholeFile("build/test_own_settings.cfg", "two_players = on\n");
  ASSERT_EQ(1, ConfigCopyFile("build/test_own_settings.cfg", TEST_RECORDED_SETTINGS));
  SettingsReset(&game_settings);
  ASSERT_EQ(1, SettingsLoadRecorded(TEST_RECORDED_SETTINGS));
  ASSERT_EQ(1, game_settings.two_players);
  SettingsReset(&game_settings);
}
