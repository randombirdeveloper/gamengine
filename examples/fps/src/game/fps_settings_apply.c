#include "game/fps_settings_apply.h"
#include <string.h>
#include "audio/audio_defs.h"
#include "core/core_defs.h"

EngineResult fps_settings_apply(
    const FpsSettings *s,
    const FpsSettingsApplyContext *ctx)
{
    if (s == NULL || ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = fps_settings_validate(s);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    if (ctx->window != NULL) {
        PlatformDisplaySettings ds = {
            .width = s->graphics.width,
            .height = s->graphics.height,
            .mode = s->graphics.display_mode,
            .vsync = s->graphics.vsync
        };
        engine_result_ignore(platform_window_set_display_settings(ctx->window, &ds));
    }

    if (ctx->audio != NULL) {
        audio_engine_set_bus_volume(ctx->audio, AUDIO_BUS_MASTER, s->audio.master_volume);
        audio_engine_set_bus_volume(ctx->audio, AUDIO_BUS_MUSIC, s->audio.music_volume);
        audio_engine_set_bus_volume(ctx->audio, AUDIO_BUS_SFX, s->audio.sfx_volume);
        audio_engine_set_bus_volume(ctx->audio, AUDIO_BUS_UI, s->audio.ui_volume);
    }

    if (ctx->i18n != NULL && s->general.locale[INDEX_FIRST] != CHAR_NULL_TERMINATOR) {
        engine_result_ignore(i18n_set_active_locale(ctx->i18n, string_view_from_cstr(s->general.locale)));
    }

    if (ctx->render_settings != NULL) {
        ctx->render_settings->fov_degrees = s->graphics.fov_degrees;
    }

    return ENGINE_RESULT_OK;
}
