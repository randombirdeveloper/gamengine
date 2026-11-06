#ifndef CORE_ENGINE_APP_STATE_TYPES_H
#define CORE_ENGINE_APP_STATE_TYPES_H
#include <string.h>
#include "audio/audio_engine.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "audio/backend_sdl3/sdl3_audio_backend.h"
#include "core/clock_defs.h"
#include "core/core_defs.h"
#include "core/engine_app_defs.h"
#include "core/engine_app_pacer.h"
#include "core/engine_bootstrap.h"
#include "core/engine_subsystems.h"
#include "core/game_module.h"
#include "core/string_view.h"
#include "core/time_accumulator.h"
#include "ecs/ecs_transform_system.h"
#include "editor/editor_overlay.h"
#include "input/input_manager.h"
#include "memory/memory_defs.h"
#include "memory/os_memory_backend.h"
#include "physics/common/physics_ecs_bridge.h"
#include "platform/backend_mock/mock_platform_backend.h"
#include "platform/backend_sdl3/sdl3_platform_backend.h"
#include "platform/platform_window.h"
#include "renderer/passes_2d/camera_controller_2d.h"
#include "scene/scene_json_loader.h"

#include "core/engine_game_runtime.h"
#include "core/engine_run_options.h"
#include "debug/frame_telemetry.h"
struct EngineApp {
    Allocator *allocator;
    bool is_running;
    bool is_headless;
    PlatformWindow window;
    void *platform_backend;
    void *audio_backend;
    PlatformBackendVTable platform_vt;
    AudioBackendVTable audio_vt;
    InputManager *input_mgr;
    AudioEngine *audio_engine;
    ClockSource clock;
    EngineAppPacer pacer;
    TimeAccumulator time_accum;
    CameraController2D camera_ctrl;
    EngineBootstrap bootstrap;
    EngineSubsystems subsystems;
    GameModuleRegistry game_modules;
    EngineGameRuntime *game_runtime;
    EngineRunOptions run_options;
    FrameTelemetry telemetry;
    EditorOverlay *editor_overlay;
    uint32_t *editor_pixels;
    uint32_t editor_px_w;
    uint32_t editor_px_h;
};

#endif
