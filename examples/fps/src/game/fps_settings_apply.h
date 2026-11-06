#ifndef GAME_FPS_SETTINGS_APPLY_H
#define GAME_FPS_SETTINGS_APPLY_H

#include "audio/audio_engine.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_render_settings.h"
#include "game/fps_settings.h"
#include "i18n/i18n_context.h"
#include "platform/platform_window.h"

typedef struct FpsSettingsApplyContext {
    PlatformWindow *window;
    AudioEngine *audio;
    I18nContext *i18n;
    FpsRenderSettings *render_settings;
} FpsSettingsApplyContext;

ENGINE_NODISCARD EngineResult fps_settings_apply(
    const FpsSettings *settings,
    const FpsSettingsApplyContext *ctx);

#endif
