#ifndef GAME_FPS_SETTINGS_H
#define GAME_FPS_SETTINGS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_settings_defs.h"
#include "platform/platform_window.h"

typedef struct FpsGeneralSettings {
    char locale[FPS_SETTINGS_LOCALE_CAP];
    float text_scale;
    bool show_fps;
    bool show_debug;
    bool reduced_motion;
    bool screen_shake;
    bool reduced_scares;
} FpsGeneralSettings;

typedef struct FpsGraphicsSettings {
    PlatformDisplayMode display_mode;
    uint32_t width;
    uint32_t height;
    bool vsync;
    float fov_degrees;
    uint32_t fps_limit;
} FpsGraphicsSettings;

typedef struct FpsAudioSettings {
    float master_volume;
    float music_volume;
    float sfx_volume;
    float ui_volume;
} FpsAudioSettings;

typedef struct FpsSettings {
    FpsGeneralSettings general;
    FpsGraphicsSettings graphics;
    FpsAudioSettings audio;
} FpsSettings;

ENGINE_NODISCARD EngineResult fps_settings_default(
    FpsSettings *out_settings);

ENGINE_NODISCARD EngineResult fps_settings_validate(
    const FpsSettings *settings);

#endif
