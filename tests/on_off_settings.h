#ifndef _TEST_ON_OFF_SETTINGS_H_
#define _TEST_ON_OFF_SETTINGS_H_

#include "pc/settings.h"

/* the settings that are either on or off, and where each is kept */
static const struct {
  const char *name;
  int pc_settings::*flag;
} on_off_settings[] = {
  { "skip_loading_screen",  &pc_settings::skip_loading_screen },
  { "speed_display",        &pc_settings::speed_display },
  { "fps_display",          &pc_settings::fps_display },
  { "spin_display",         &pc_settings::spin_display },
  { "box_display",          &pc_settings::box_display },
  { "skip_splash_screens",  &pc_settings::skip_splash_screens },
  { "fix_model_draw_order", &pc_settings::fix_model_draw_order },
  { "spin_ledge_jump",      &pc_settings::spin_ledge_jump },
  { "double_jump",          &pc_settings::double_jump },
  { "hyper_spin",           &pc_settings::hyper_spin },
  { "slide",                &pc_settings::slide },
  { "shadow_outline",       &pc_settings::shadow_outline },
  { "first_person",         &pc_settings::first_person },
  { "show_snout",           &pc_settings::show_snout },
  { "third_person",         &pc_settings::third_person },
  { "replay_inputs",        &pc_settings::replay_inputs },
  { "show_replay_label",    &pc_settings::show_replay_label },
  { "fullscreen",           &pc_settings::fullscreen },
  { "widescreen",           &pc_settings::widescreen },
  { "memory_card",          &pc_settings::memory_card },
  { "gemless_saving",       &pc_settings::gemless_saving },
  { "mute",                 &pc_settings::mute },
  { "two_players",          &pc_settings::two_players },
  { "friendly_fire",        &pc_settings::friendly_fire },
  { "last_one_standing",    &pc_settings::last_one_standing },
  { "death_proof_gems",     &pc_settings::death_proof_gems },
  { "time_trials",          &pc_settings::time_trials },
};

#define ON_OFF_SETTING_COUNT (int)(sizeof(on_off_settings)/sizeof(on_off_settings[0]))

#endif /* _TEST_ON_OFF_SETTINGS_H_ */
