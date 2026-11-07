#include "game/fps_settings.h"
#include <string.h>
#include "core/core_defs.h"

EngineResult fps_settings_default(FpsSettings *out_settings)
{
    if (out_settings == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_settings, (int)INDEX_FIRST, sizeof(FpsSettings));

    memcpy(out_settings->general.locale, FPS_SETTINGS_DEFAULT_LOCALE, sizeof(FPS_SETTINGS_DEFAULT_LOCALE));
    out_settings->general.text_scale = FPS_SETTINGS_DEFAULT_SCALE;
    out_settings->general.show_fps = true;
    out_settings->general.show_debug = false;
    out_settings->general.reduced_motion = false;
    out_settings->general.screen_shake = true;
    out_settings->general.reduced_scares = false;

    out_settings->graphics.display_mode = PLATFORM_DISPLAY_WINDOWED;
    out_settings->graphics.width = FPS_SETTINGS_DEFAULT_WIDTH;
    out_settings->graphics.height = FPS_SETTINGS_DEFAULT_HEIGHT;
    out_settings->graphics.vsync = true;
    out_settings->graphics.fov_degrees = FPS_SETTINGS_DEFAULT_FOV;
    out_settings->graphics.fps_limit = FPS_SETTINGS_DEFAULT_FPS_LIMIT;

    out_settings->audio.master_volume = FPS_SETTINGS_VOL_DEFAULT_MASTER;
    out_settings->audio.music_volume = FPS_SETTINGS_VOL_DEFAULT_MUSIC;
    out_settings->audio.sfx_volume = FPS_SETTINGS_VOL_DEFAULT_SFX;
    out_settings->audio.ui_volume = FPS_SETTINGS_VOL_DEFAULT_UI;

    return ENGINE_RESULT_OK;
}

EngineResult fps_settings_validate(const FpsSettings *s)
{
    if (s == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (s->general.text_scale < FPS_SETTINGS_SCALE_MIN || s->general.text_scale > FPS_SETTINGS_SCALE_MAX) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (s->graphics.width < FPS_SETTINGS_MIN_WIDTH || s->graphics.width > FPS_SETTINGS_MAX_WIDTH ||
        s->graphics.height < FPS_SETTINGS_MIN_HEIGHT || s->graphics.height > FPS_SETTINGS_MAX_HEIGHT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (s->graphics.fov_degrees < FPS_SETTINGS_MIN_FOV || s->graphics.fov_degrees > FPS_SETTINGS_MAX_FOV) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (s->audio.master_volume < FPS_SETTINGS_VOL_MIN || s->audio.master_volume > FPS_SETTINGS_VOL_MAX ||
        s->audio.music_volume < FPS_SETTINGS_VOL_MIN || s->audio.music_volume > FPS_SETTINGS_VOL_MAX ||
        s->audio.sfx_volume < FPS_SETTINGS_VOL_MIN || s->audio.sfx_volume > FPS_SETTINGS_VOL_MAX ||
        s->audio.ui_volume < FPS_SETTINGS_VOL_MIN || s->audio.ui_volume > FPS_SETTINGS_VOL_MAX) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}
