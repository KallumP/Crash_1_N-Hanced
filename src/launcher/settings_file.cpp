/*
 * settings.cfg for the launcher: read with the game's own settings parser,
 * and saved by changing (or adding) each setting's line, keeping the rest
 * of the file as it is; and the rules between settings that the launcher's
 * switches keep, such as first and third person never both being on
 */
#include <SDL2/SDL.h>
#include <stdio.h>
#include "settings_file.h"
#include "text_file.h"

/*
 * read the settings file at path into s, skipping invalid lines.
 * returns 0 (leaving s the defaults) if there isn't one.
 */
int ReadSettingsFile(const char *path, pc_settings *s) {
  FILE *file;
  char line[128];

  SettingsReset(s);
  file = fopen(path, "rb");
  if (!file) { return 0; }
  while (fgets(line, sizeof(line), file)) {
    SettingsParseLine(line, s);
  }
  fclose(file);
  return 1;
}

static void AppendSettingLine(text_builder *b, const char *name, const char *value) {
  AppendString(b, name);
  AppendString(b, " = ");
  AppendString(b, value);
}

/*
 * text (a settings file's) with each line for setting name changed to set it
 * to value (every one, as the game reads the last), or a line added at the
 * end if there isn't one. the other lines, commented out ones included, and
 * the line endings stay as they are. returns the new text, to SDL_free.
 */
char *SetSettingLine(const char *text, const char *name, const char *value) {
  text_builder b = { 0 };
  const char *line, *next, *line_end, *eol, *line_value;
  char buf[128];
  int found;

  eol = LineEndingOf(text);
  AppendString(&b, "");
  found = 0;
  for (line=text;*line;line=next) {
    line_end = EndOfLine(line, &next);
    line_value = ConfigLineValue(line, line_end - line, name, buf, sizeof(buf));
    if (line_value && SDL_strcasecmp(line_value, value) != 0) {
      AppendSettingLine(&b, name, value);
      AppendText(&b, line_end, next - line_end);
    }
    else {
      AppendText(&b, line, next - line);
    }
    found = found || line_value;
  }
  if (!found) {
    if (b.len > 0 && b.data[b.len-1] != '\n') { AppendString(&b, eol); }
    AppendSettingLine(&b, name, value);
    AppendString(&b, eol);
  }
  return b.data;
}

/*
 * text (a settings file's) with its lines setting name commented out with
 * "# ", so the setting takes its default. returns the new text, to SDL_free.
 */
char *CommentOutSettingLine(const char *text, const char *name) {
  text_builder b = { 0 };
  const char *line, *next;
  char buf[128];

  AppendString(&b, "");
  for (line=text;*line;line=next) {
    if (ConfigLineValue(line, EndOfLine(line, &next) - line, name, buf, sizeof(buf))) {
      AppendString(&b, "# ");
    }
    AppendText(&b, line, next - line);
  }
  return b.data;
}

/* text with name commented out, freeing text */
static char *CommentOutLine(char *text, const char *name) {
  char *changed;

  changed = CommentOutSettingLine(text, name);
  SDL_free(text);
  return changed;
}

/* text with name set to value, freeing text */
static char *ReplaceSettingLine(char *text, const char *name, const char *value) {
  char *changed;

  changed = SetSettingLine(text, name, value);
  SDL_free(text);
  return changed;
}

static char *ReplaceOnOffLine(char *text, const char *name, int on) {
  return ReplaceSettingLine(text, name, on ? "on" : "off");
}

static char *ReplaceNumberLine(char *text, const char *name, uint32_t number) {
  char value[16];

  SDL_snprintf(value, sizeof(value), "%u", number);
  return ReplaceSettingLine(text, name, value);
}

static char *ReplaceColorLine(char *text, const char *name, uint32_t color) {
  char value[SETTINGS_COLOR_DIGITS + 1];

  SDL_snprintf(value, sizeof(value), "%06x", color);
  return ReplaceSettingLine(text, name, value);
}

static char *ReplaceModelLine(char *text, const char *name, const player_model *model) {
  char value[STANDIN_VALUE_MAX];

  StandInFormatModel(model, value);
  return ReplaceSettingLine(text, name, value);
}

/* text (a settings file's, to SDL_free) with every setting in s set */
static char *SettingsTextWith(char *text, const pc_settings *s) {
  int i;

  text = ReplaceOnOffLine(text, "skip_loading_screen", s->skip_loading_screen);
  text = ReplaceNumberLine(text, "loading_screen_min_ms", s->loading_screen_min_ms);
  text = ReplaceOnOffLine(text, "speed_display", s->speed_display);
  text = ReplaceOnOffLine(text, "fps_display", s->fps_display);
  text = ReplaceOnOffLine(text, "spin_display", s->spin_display);
  text = ReplaceOnOffLine(text, "death_proof_gems", s->death_proof_gems);
  text = ReplaceOnOffLine(text, "time_trials", s->time_trials);
  text = ReplaceOnOffLine(text, "box_display", s->box_display);
  text = ReplaceOnOffLine(text, "skip_splash_screens", s->skip_splash_screens);
  text = ReplaceOnOffLine(text, "fix_model_draw_order", s->fix_model_draw_order);
  text = ReplaceOnOffLine(text, "spin_ledge_jump", s->spin_ledge_jump);
  text = ReplaceOnOffLine(text, "double_jump", s->double_jump);
  text = ReplaceOnOffLine(text, "hyper_spin", s->hyper_spin);
  text = ReplaceOnOffLine(text, "slide", s->slide);
  text = ReplaceOnOffLine(text, "shadow_outline", s->shadow_outline);
  text = ReplaceOnOffLine(text, "first_person", s->first_person);
  text = ReplaceOnOffLine(text, "show_snout", s->show_snout);
  text = ReplaceOnOffLine(text, "third_person", s->third_person);
  text = ReplaceNumberLine(text, "look_sensitivity", s->look_sensitivity);
  text = ReplaceOnOffLine(text, "two_players", s->two_players);
  text = ReplaceOnOffLine(text, "friendly_fire", s->friendly_fire);
  text = ReplaceOnOffLine(text, "last_one_standing", s->last_one_standing);
  text = ReplaceOnOffLine(text, "replay_inputs", s->replay_inputs);
  text = ReplaceNumberLine(text, "replay_speed", s->replay_speed);
  text = ReplaceOnOffLine(text, "show_replay_label", s->show_replay_label);
  text = ReplaceNumberLine(text, "frame_rate", s->frame_rate);
  text = ReplaceOnOffLine(text, "fullscreen", s->fullscreen);
  text = ReplaceOnOffLine(text, "widescreen", s->widescreen);
  text = ReplaceOnOffLine(text, "memory_card", s->memory_card);
  text = ReplaceOnOffLine(text, "gemless_saving", s->gemless_saving);
  text = ReplaceOnOffLine(text, "mute", s->mute);
  for (i=0;i<SETTINGS_COLOR_COUNT;i++)
    text = ReplaceColorLine(text, settings_colors[i].name, SettingsColorValue(s, i));
  text = ReplaceModelLine(text, "p1_model", &s->models[0]);
  text = ReplaceModelLine(text, "p2_model", &s->models[1]);
  if (s->boot_level[0]) {
    text = ReplaceSettingLine(text, "boot_level", s->boot_level);
  }
  else {
    text = CommentOutLine(text, "boot_level"); /* no custom level */
  }
  return text;
}

/*
 * save s to the settings file at path, keeping its other lines. without
 * one, it starts from the example settings file at example_path (if there
 * is one), keeping its comments. returns 0 if it can't be written.
 */
int SaveSettingsFile(const char *path, const char *example_path, const pc_settings *s) {
  char *text;
  int saved;

  text = ReadWholeFile(path);
  if (!text) { text = ReadWholeFile(example_path); }
  if (!text) { text = SDL_strdup(""); }
  text = SettingsTextWith(text, s);
  saved = WriteWholeFile(path, text);
  SDL_free(text);
  return saved;
}

/* whether a and b set the same settings (boot_level by its text, not what's after it) */
int AreSettingsEqual(const pc_settings *a, const pc_settings *b) {
  return a->skip_loading_screen == b->skip_loading_screen
    && a->loading_screen_min_ms == b->loading_screen_min_ms
    && a->speed_display == b->speed_display
    && a->fps_display == b->fps_display
    && a->spin_display == b->spin_display
    && a->box_display == b->box_display
    && a->skip_splash_screens == b->skip_splash_screens
    && a->fix_model_draw_order == b->fix_model_draw_order
    && a->spin_ledge_jump == b->spin_ledge_jump
    && a->double_jump == b->double_jump
    && a->hyper_spin == b->hyper_spin
    && a->slide == b->slide
    && a->shadow_outline == b->shadow_outline
    && a->first_person == b->first_person
    && a->show_snout == b->show_snout
    && a->third_person == b->third_person
    && a->look_sensitivity == b->look_sensitivity
    && a->two_players == b->two_players
    && a->friendly_fire == b->friendly_fire
    && a->last_one_standing == b->last_one_standing
    && a->death_proof_gems == b->death_proof_gems
    && a->time_trials == b->time_trials
    && a->replay_inputs == b->replay_inputs
    && a->replay_speed == b->replay_speed
    && a->show_replay_label == b->show_replay_label
    && a->frame_rate == b->frame_rate
    && a->fullscreen == b->fullscreen
    && a->widescreen == b->widescreen
    && a->memory_card == b->memory_card
    && a->gemless_saving == b->gemless_saving
    && a->mute == b->mute
    && OutfitsEqual(&a->outfits[0], &b->outfits[0])
    && OutfitsEqual(&a->outfits[1], &b->outfits[1])
    && StandInModelsEqual(&a->models[0], &b->models[0])
    && StandInModelsEqual(&a->models[1], &b->models[1])
    && SDL_strcmp(a->boot_level, b->boot_level) == 0;
}

/* settings that failed to save aren't tried again until they change */
int SettingsNeedSaving(const pc_settings *now, const pc_settings *saved,
  const pc_settings *last_failed) {
  return !AreSettingsEqual(now, saved) && !AreSettingsEqual(now, last_failed);
}

/* first and third person can't both be on, so turning one on turns the other off */
void ToggleFirstPerson(pc_settings *s) {
  s->first_person = !s->first_person;
  if (s->first_person) { s->third_person = 0; }
}

void ToggleThirdPerson(pc_settings *s) {
  s->third_person = !s->third_person;
  if (s->third_person) { s->first_person = 0; }
}

/* co-op plays with the game's own camera, so it turns first and third person off */
void ToggleCouchCoop(pc_settings *s) {
  s->two_players = !s->two_players;
  if (!s->two_players) { return; }
  s->first_person = 0;
  s->third_person = 0;
}

uint32_t StepSetting(uint32_t value, int step, uint32_t min, uint32_t max) {
  int64_t next = (int64_t)value + step;

  if (next < min) { return min; }
  if (next > max) { return max; }
  return (uint32_t)next;
}
