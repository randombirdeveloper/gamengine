#ifndef GAME_FPS_GAME_MODULE_TYPES_H
#define GAME_FPS_GAME_MODULE_TYPES_H
#include "game/fps_game_module.h"
#include "game/fps_gpu_view.h"
#include "assets/loader_audio_wav.h"
#include "audio/audio_clip_convert.h"
#include "game/fps_hud_texts.h"
#include "game/fps_input.h"
#include "game/fps_scene_bindings.h"
struct FpsGameModule {
    Allocator *allocator;
    PlatformWindow *window;
    InputManager *input_mgr;
    AudioEngine *audio_engine;
    VfsContext *vfs;
    I18nContext *i18n;
    EcsWorld *ecs;
    FpsSceneComponentTypes scene_types;
    FpsHudTexts hud_texts;
    FpsGame *game;
    FpsWeaponSettings weapon_settings;
    bool has_weapon_settings;
    FpsFeedbackConfig feedback_config;
    FpsFeedbackStream *feedback;
    FpsFeedbackWriter feedback_writer;
    uint32_t feedback_session;
    uint64_t feedback_consumed[FPS_FEEDBACK_CONSUMER_COUNT];
    FpsInputSettings input_settings;
    StringId input_actions[FPS_INPUT_ACTION_COUNT];
    FpsGameInput pending_input;
    bool input_initialized;
    FpsRenderSnapshot previous_snapshot;
    FpsRenderSnapshot current_snapshot;
    FpsRenderSnapshot render_snapshot;
    float render_alpha;
    bool has_previous_state;
    FpsView *view;
    FpsGpuView *gpu_view;
    AudioMonoClip audio_clips[FPS_AUDIO_EVENT_COUNT];
    float audio_gains[FPS_AUDIO_EVENT_COUNT];
    Handle ambience_voice;
    Handle oneshot_voices[AUDIO_MAX_VOICES];
    size_t voice_cursor;
    EngineResult pending_error;
    bool is_initialized;
};

#endif
