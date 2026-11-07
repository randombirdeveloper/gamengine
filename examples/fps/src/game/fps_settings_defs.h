#ifndef GAME_FPS_SETTINGS_DEFS_H
#define GAME_FPS_SETTINGS_DEFS_H

#include <stdbool.h>
#include <stdint.h>

#define FPS_SETTINGS_VERSION 2U
#define FPS_SETTINGS_LOCALE_CAP 16U
#define FPS_SETTINGS_BUFFER_CAP 1024U

#define FPS_SETTINGS_URI_USER "@user://settings.cfg"
#define FPS_SETTINGS_URI_DEFAULT "@config://fps_settings_default.cfg"
#define FPS_SETTINGS_URI_DISPLAY "@config://fps_display.cfg"

#define FPS_SETTINGS_DEFAULT_LOCALE "tr-TR"
#define FPS_SETTINGS_LOCALE_TR "tr-TR"
#define FPS_SETTINGS_LOCALE_EN "en-US"

#define FPS_SETTINGS_DEFAULT_SCALE 1.0f
#define FPS_SETTINGS_SCALE_MIN 0.75f
#define FPS_SETTINGS_SCALE_MAX 1.50f
#define FPS_SETTINGS_SCALE_STEP 0.25f

#define FPS_SETTINGS_DEFAULT_WIDTH 1280U
#define FPS_SETTINGS_DEFAULT_HEIGHT 720U
#define FPS_SETTINGS_MIN_WIDTH 640U
#define FPS_SETTINGS_MIN_HEIGHT 360U
#define FPS_SETTINGS_MAX_WIDTH 7680U
#define FPS_SETTINGS_MAX_HEIGHT 4320U

#define FPS_SETTINGS_DEFAULT_FOV 65.0f
#define FPS_SETTINGS_MIN_FOV 50.0f
#define FPS_SETTINGS_MAX_FOV 110.0f
#define FPS_SETTINGS_DEFAULT_FPS_LIMIT 60U

#define FPS_SETTINGS_VOL_MIN 0.0f
#define FPS_SETTINGS_VOL_MAX 1.0f
#define FPS_SETTINGS_VOL_STEP 0.05f
#define FPS_SETTINGS_VOL_DEFAULT_MASTER 1.0f
#define FPS_SETTINGS_VOL_DEFAULT_MUSIC 0.8f
#define FPS_SETTINGS_VOL_DEFAULT_SFX 0.9f
#define FPS_SETTINGS_VOL_DEFAULT_UI 0.85f

#define FPS_SETTINGS_KEY_LOCALE "fps.general.locale"
#define FPS_SETTINGS_KEY_SCALE "fps.general.text_scale"
#define FPS_SETTINGS_KEY_SHOW_FPS "fps.general.show_fps"
#define FPS_SETTINGS_KEY_SHOW_DEBUG "fps.general.show_debug"
#define FPS_SETTINGS_KEY_REDUCED_MOTION "fps.general.reduced_motion"
#define FPS_SETTINGS_KEY_SCREEN_SHAKE "fps.general.screen_shake"
#define FPS_SETTINGS_KEY_REDUCED_SCARES "fps.general.reduced_scares"

#define FPS_SETTINGS_KEY_DISPLAY_MODE "fps.graphics.display_mode"
#define FPS_SETTINGS_KEY_WIDTH "fps.graphics.width"
#define FPS_SETTINGS_KEY_HEIGHT "fps.graphics.height"
#define FPS_SETTINGS_KEY_VSYNC "fps.graphics.vsync"
#define FPS_SETTINGS_KEY_FOV "fps.graphics.fov_degrees"
#define FPS_SETTINGS_KEY_FPS_LIMIT "fps.graphics.fps_limit"

#define FPS_SETTINGS_KEY_MASTER_VOL "fps.audio.master_volume"
#define FPS_SETTINGS_KEY_MUSIC_VOL "fps.audio.music_volume"
#define FPS_SETTINGS_KEY_SFX_VOL "fps.audio.sfx_volume"
#define FPS_SETTINGS_KEY_UI_VOL "fps.audio.ui_volume"

#define FPS_SETTINGS_STR_TRUE "true"
#define FPS_SETTINGS_STR_FALSE "false"
#define FPS_SETTINGS_SAVE_FMT "[fps.general]\nlocale = \"%s\"\ntext_scale = %.2f\nshow_fps = %s\nshow_debug = %s\nreduced_motion = %s\nscreen_shake = %s\n\n[fps.graphics]\ndisplay_mode = %u\nwidth = %u\nheight = %u\nvsync = %s\nfov_degrees = %.1f\nfps_limit = %u\n\n[fps.audio]\nmaster_volume = %.2f\nmusic_volume = %.2f\nsfx_volume = %.2f\nui_volume = %.2f\n"

#endif
