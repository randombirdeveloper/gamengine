#include "core/engine_app.h"
#include <string.h>
#include <time.h>
#include "audio/audio_engine.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "audio/backend_sdl3/sdl3_audio_backend.h"
#include "core/clock_defs.h"
#include "core/clock_source.h"
#include "core/core_defs.h"
#include "core/engine_app_defs.h"
#include "core/engine_bootstrap.h"
#include "core/engine_subsystems.h"
#include "core/string_view.h"
#include "core/time_accumulator.h"
#include "ecs/ecs_transform_system.h"
#include "game/dungeon_game.h"
#include "game/dungeon_view.h"
#include "input/input_manager.h"
#include "memory/memory_defs.h"
#include "memory/os_memory_backend.h"
#include "physics/common/physics_ecs_bridge.h"
#include "platform/backend_mock/mock_platform_backend.h"
#include "platform/backend_sdl3/sdl3_platform_backend.h"
#include "platform/platform_window.h"
#include "renderer/passes_2d/camera_controller_2d.h"

struct EngineApp {
    Allocator *allocator;
    bool is_running;
    bool is_headless;
    size_t headless_frame_limit;
    size_t headless_frames_run;
    PlatformWindow window;
    void *platform_backend;
    void *audio_backend;
    PlatformBackendVTable platform_vt;
    AudioBackendVTable audio_vt;
    InputManager *input_mgr;
    AudioEngine *audio_engine;
    ClockSource clock;
    TimeAccumulator time_accum;
    CameraController2D camera_ctrl;
    EngineBootstrap bootstrap;
    EngineSubsystems subsystems;
    DungeonGame *dungeon_game;
    DungeonView *dungeon_view;
};

static uint64_t app_clock_now_ticks(void *user_data)
{
    struct timespec ts = {0};
    (void)user_data;
    if (timespec_get(&ts, TIME_UTC) == ENGINE_APP_TIME_FAILURE) {
        return CLOCK_TICKS_ZERO;
    }
    return ((uint64_t)ts.tv_sec * ENGINE_APP_NSEC_PER_SEC) + (uint64_t)ts.tv_nsec;
}

static uint64_t app_clock_frequency(void *user_data)
{
    (void)user_data;
    return ENGINE_APP_NSEC_PER_SEC;
}

static bool check_headless_flag(int argc, char **argv)
{
    StringView headless_view = string_view_from_cstr(ENGINE_APP_FLAG_HEADLESS);
    if (argv == NULL || argc <= ENGINE_APP_ARGC_ZERO) {
        return false;
    }
    for (int idx = ENGINE_APP_ARG_START; idx < argc; idx += ENGINE_APP_ARG_STEP) {
        if (string_view_equals(string_view_from_cstr(argv[idx]), headless_view)) {
            return true;
        }
    }
    return false;
}

static EngineResult init_backends(EngineApp *app)
{
    EngineResult s = app->is_headless ?
        mock_platform_backend_create(app->allocator, (MockPlatformBackend **)&app->platform_backend) :
        sdl3_platform_backend_create(app->allocator, (Sdl3PlatformBackend **)&app->platform_backend);
    app->platform_vt = app->is_headless ? mock_platform_backend_vtable() : sdl3_platform_backend_vtable();
    if (s == ENGINE_RESULT_OK) {
        s = app->is_headless ?
            mock_audio_backend_create(app->allocator, (MockAudioBackend **)&app->audio_backend) :
            sdl3_audio_backend_create(app->allocator, (Sdl3AudioBackend **)&app->audio_backend);
        app->audio_vt = app->is_headless ? mock_audio_backend_vtable() : sdl3_audio_backend_vtable();
    }
    return s;
}

static EngineResult init_subsystems(EngineApp *app, Allocator *allocator)
{
    AudioSpec audio_spec = audio_spec_default();
    ClockSourceVTable clock_vt = {app_clock_now_ticks, app_clock_frequency};
    TimeAccumulatorConfig time_cfg = {ENGINE_APP_FIXED_DT_SECONDS, ENGINE_APP_MAX_FRAME_CLAMP_SECONDS, ENGINE_APP_TIME_SCALE_DEFAULT};
    PlatformWindowConfig win_cfg = platform_window_config_default();
    memcpy(win_cfg.title_utf8, ENGINE_APP_TITLE_DEFAULT, sizeof(ENGINE_APP_TITLE_DEFAULT));
    EngineResult status = engine_subsystems_init(&app->subsystems, allocator, NULL);
    if (status == ENGINE_RESULT_OK) {
        status = init_backends(app);
    }
    if (status == ENGINE_RESULT_OK) {
        status = platform_window_create(&app->platform_vt, app->platform_backend, &win_cfg, &app->window);
    }
    if (status == ENGINE_RESULT_OK) {
        status = audio_engine_create(allocator, &app->audio_vt, app->audio_backend, &audio_spec, &app->audio_engine);
    }
    if (status == ENGINE_RESULT_OK) {
        status = input_manager_create(allocator, NULL, string_view_empty(), &app->input_mgr);
    }
    if (status == ENGINE_RESULT_OK) {
        status = clock_source_init(&app->clock, &clock_vt, NULL);
    }
    if (status == ENGINE_RESULT_OK) {
        status = time_accumulator_init(&app->time_accum, &time_cfg);
    }
    if (status == ENGINE_RESULT_OK) {
        status = camera_controller_2d_init(&app->camera_ctrl, vec2_zero(), CAMERA_DEFAULT_ORTHO_SIZE, CAMERA_DEFAULT_ASPECT_RATIO);
    }
    if (status == ENGINE_RESULT_OK) {
        status = dungeon_game_create(allocator, DUNGEON_GEN_DEFAULT_SEED, &app->dungeon_game);
    }
    if (status == ENGINE_RESULT_OK) {
        status = dungeon_view_create(allocator, DUNGEON_VIEW_WIDTH, DUNGEON_VIEW_HEIGHT, &app->dungeon_view);
    }
    return status;
}

EngineResult engine_app_create(
    Allocator *allocator,
    int argc,
    char **argv,
    EngineApp **out_app)
{
    EngineApp *app = NULL;
    if (allocator == NULL || out_app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_app = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(EngineApp), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&app);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    app->allocator = allocator;
    app->is_headless = check_headless_flag(argc, argv);
    app->headless_frame_limit = ENGINE_APP_HEADLESS_MAX_FRAMES;
    status = engine_bootstrap_init(&app->bootstrap, allocator, app->is_headless);
    if (status == ENGINE_RESULT_OK) {
        status = init_subsystems(app, allocator);
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(engine_app_destroy(app));
        return status;
    }
    app->is_running = true;
    *out_app = app;
    return ENGINE_RESULT_OK;
}

EngineResult engine_app_destroy(EngineApp *app)
{
    if (app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = app->allocator;
    if (app->dungeon_view != NULL) {
        engine_result_ignore(dungeon_view_destroy(app->dungeon_view));
    }
    if (app->dungeon_game != NULL) {
        engine_result_ignore(dungeon_game_destroy(app->dungeon_game));
    }
    engine_result_ignore(engine_subsystems_cleanup(&app->subsystems));
    engine_result_ignore(input_manager_destroy(app->input_mgr));
    engine_result_ignore(audio_engine_destroy(app->audio_engine));
    if (app->window.is_open) {
        engine_result_ignore(platform_window_destroy(&app->window));
    }
    if (app->audio_backend != NULL) {
        engine_result_ignore(app->is_headless ? mock_audio_backend_destroy((MockAudioBackend *)app->audio_backend) : sdl3_audio_backend_destroy((Sdl3AudioBackend *)app->audio_backend));
    }
    if (app->platform_backend != NULL) {
        engine_result_ignore(app->is_headless ? mock_platform_backend_destroy((MockPlatformBackend *)app->platform_backend) : sdl3_platform_backend_destroy((Sdl3PlatformBackend *)app->platform_backend));
    }
    engine_result_ignore(engine_bootstrap_cleanup(&app->bootstrap));
    return allocator_free(allocator, app, sizeof(EngineApp));
}

static void process_frame_events(EngineApp *app)
{
    PlatformEvent events[ENGINE_APP_EVENT_QUEUE_CAPACITY] = {0};
    size_t event_count = SIZE_ZERO;

    input_manager_new_frame(app->input_mgr);
    if (platform_window_poll_events(&app->window, events, ENGINE_APP_EVENT_QUEUE_CAPACITY, &event_count) != ENGINE_RESULT_OK) {
        return;
    }
    for (size_t idx = INDEX_FIRST; idx < event_count; idx += INDEX_STEP) {
        const PlatformEvent *ev = &events[idx];
        if (ev->type == PLATFORM_EVENT_WINDOW_CLOSE) {
            app->is_running = false;
        } else if (ev->type == PLATFORM_EVENT_KEY_DOWN && app->dungeon_game != NULL) {
            dungeon_menu_handle_key_down(dungeon_game_get_menu(app->dungeon_game), (uint32_t)ev->data.key.scancode);
        }
        input_manager_process_event(app->input_mgr, ev);
    }
}

static void pace_frame_rate(EngineApp *app, uint64_t start_ticks)
{
    if (app->is_headless) {
        app->headless_frames_run += SIZE_ONE;
        if (app->headless_frames_run >= app->headless_frame_limit) {
            app->is_running = false;
        }
        return;
    }
    double elapsed = clock_source_elapsed_seconds(&app->clock, start_ticks, clock_source_now_ticks(&app->clock));
    if (elapsed < ENGINE_APP_FIXED_DT_SECONDS) {
        uint32_t ms = (uint32_t)((ENGINE_APP_FIXED_DT_SECONDS - elapsed) * ENGINE_APP_MS_PER_SECOND);
        if (ms >= ENGINE_APP_MIN_DELAY_MS) {
            platform_window_delay_ms(&app->window, ms);
        }
    }
}

EngineResult engine_app_run(EngineApp *app)
{
    if (app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint64_t prev_ticks = clock_source_now_ticks(&app->clock);
    while (app->is_running) {
        uint64_t curr_ticks = clock_source_now_ticks(&app->clock);
        double delta_sec = clock_source_elapsed_seconds(&app->clock, prev_ticks, curr_ticks);
        prev_ticks = curr_ticks;

        engine_result_ignore(frame_arena_begin_frame(&app->subsystems.frame_arena));
        process_frame_events(app);
        if (!app->is_running) {
            break;
        }
        engine_result_ignore(time_accumulator_update(&app->time_accum, delta_sec));
        while (time_accumulator_consume_step(&app->time_accum)) {
            if (app->dungeon_game != NULL) {
                engine_result_ignore(dungeon_game_handle_input(app->dungeon_game, input_manager_device_state(app->input_mgr)));
                engine_result_ignore(dungeon_game_update(app->dungeon_game, (float)ENGINE_APP_FIXED_DT_SECONDS));
                if (dungeon_menu_is_quit_requested(dungeon_game_get_menu_const(app->dungeon_game))) {
                    app->is_running = false;
                }
            }
            engine_result_ignore(physics_ecs_bridge_step_2d(&app->subsystems.world2d, &app->subsystems.ecs, app->subsystems.transform_type, (float)ENGINE_APP_FIXED_DT_SECONDS));
            engine_result_ignore(physics_ecs_bridge_step_3d(&app->subsystems.world3d, &app->subsystems.ecs, app->subsystems.transform_type, (float)ENGINE_APP_FIXED_DT_SECONDS));
        }
        engine_result_ignore(ecs_transform_system_update(&app->subsystems.ecs, app->subsystems.transform_type));
        Transform3D cam_tf;
        CameraComponent cam_comp;
        engine_result_ignore(camera_controller_2d_update(&app->camera_ctrl, (float)delta_sec, &cam_tf, &cam_comp));
        audio_engine_update(app->audio_engine);
        if (app->dungeon_view != NULL && app->dungeon_game != NULL) {
            engine_result_ignore(dungeon_view_render(app->dungeon_view, app->dungeon_game, &app->window, (float)delta_sec));
        }
        pace_frame_rate(app, curr_ticks);
    }
    return ENGINE_RESULT_OK;
}

bool engine_app_is_running(const EngineApp *app) { return (app != NULL) && app->is_running; }
CameraController2D *engine_app_get_camera_controller(EngineApp *app) { return (app != NULL) ? &app->camera_ctrl : NULL; }
DungeonGame *engine_app_get_dungeon_game(EngineApp *app) { return (app != NULL) ? app->dungeon_game : NULL; }
DungeonView *engine_app_get_dungeon_view(EngineApp *app) { return (app != NULL) ? app->dungeon_view : NULL; }

int engine_app_main(int argc, char **argv)
{
    OsMemoryBackend os_mem = {0};
    Allocator *allocator = NULL;
    EngineApp *app = NULL;
    if (os_memory_backend_init(&os_mem, &allocator) != ENGINE_RESULT_OK ||
        engine_app_create(allocator, argc, argv, &app) != ENGINE_RESULT_OK) {
        return EXIT_CODE_FAILURE;
    }
    EngineResult status = engine_app_run(app);
    engine_result_ignore(engine_app_destroy(app));
    return (status == ENGINE_RESULT_OK) ? EXIT_CODE_SUCCESS : EXIT_CODE_FAILURE;
}
