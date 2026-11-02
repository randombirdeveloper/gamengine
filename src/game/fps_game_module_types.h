#ifndef GAME_FPS_GAME_MODULE_TYPES_H
#define GAME_FPS_GAME_MODULE_TYPES_H
#include "game/fps_game_module.h"
#include "game/fps_gpu_view.h"
#include "assets/loader_audio_wav.h"
#include "game/fps_hud_texts.h"
struct FpsGameModule {
    Allocator *allocator;
    PlatformWindow *window;
    InputManager *input_mgr;
    AudioEngine *audio_engine;
    VfsContext *vfs;
    I18nContext *i18n;
    FpsHudTexts hud_texts;
    FpsGame *game;
    FpsGame previous_game;
    FpsGame render_game;
    float render_alpha;
    bool has_previous_state;
    FpsView *view;
    FpsGpuView *gpu_view;
    AssetAudioWav *wav_assets[FPS_AUDIO_EVENT_COUNT];
    AssetAudioWav *ambience_wav;
    Handle ambience_voice;
    bool is_initialized;
};

#endif
