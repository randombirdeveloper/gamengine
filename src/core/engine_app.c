#include "core/engine_app.h"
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
    EditorOverlay *editor_overlay;
    uint32_t *editor_pixels;
    uint32_t editor_px_w;
    uint32_t editor_px_h;
};

static void present_custom_frame(EngineApp *app, bool is_editor)
{
    uint32_t w = app->window.config.width, h = app->window.config.height;
    if (!engine_bootstrap_ensure_pixel_buffer(app->allocator, &app->editor_pixels, &app->editor_px_w, &app->editor_px_h, w, h)) { return; }
    if (is_editor) {
        engine_result_ignore(editor_overlay_render(app->editor_overlay, app->editor_pixels, w, h));
    } else {
        float alpha = (float)time_accumulator_alpha(&app->time_accum);
        engine_subsystems_render_2d_frame_interpolated(&app->subsystems, app->editor_pixels, w, h, alpha);
    }
    engine_result_ignore(platform_window_present_framebuffer(&app->window, app->editor_pixels, w, h));
}

static EngineResult init_backends(EngineApp *app)
{
    app->platform_vt = app->is_headless ? mock_platform_backend_vtable() : sdl3_platform_backend_vtable();
    app->audio_vt = app->is_headless ? mock_audio_backend_vtable() : sdl3_audio_backend_vtable();
    EngineResult s = app->is_headless ? mock_platform_backend_create(app->allocator, (MockPlatformBackend **)&app->platform_backend) : sdl3_platform_backend_create(app->allocator, (Sdl3PlatformBackend **)&app->platform_backend);
    if (s == ENGINE_RESULT_OK) {
        s = app->is_headless ? mock_audio_backend_create(app->allocator, (MockAudioBackend **)&app->audio_backend) : sdl3_audio_backend_create(app->allocator, (Sdl3AudioBackend **)&app->audio_backend);
    }
    return s;
}

static uint64_t engine_clock_now_ticks(void *user_data)
{
    return platform_window_get_counter((const PlatformWindow *)user_data);
}

static uint64_t engine_clock_frequency(void *user_data)
{
    return platform_window_get_frequency((const PlatformWindow *)user_data);
}

static EngineResult init_subsystems(EngineApp *app, Allocator *allocator)
{
    AudioSpec audio_spec = audio_spec_default();
    TimeAccumulatorConfig time_cfg = {ENGINE_APP_FIXED_DT_SECONDS, ENGINE_APP_MAX_FRAME_CLAMP_SECONDS, ENGINE_APP_TIME_SCALE_DEFAULT, CLOCK_MAX_SUBSTEPS_DEFAULT};
    PlatformWindowConfig win_cfg = platform_window_config_default();
    memcpy(win_cfg.title_utf8, ENGINE_APP_TITLE_DEFAULT, sizeof(ENGINE_APP_TITLE_DEFAULT));
    engine_bootstrap_apply_app_config(&app->bootstrap, &time_cfg, &win_cfg);
    EngineResult status = engine_subsystems_init(&app->subsystems, allocator, NULL);
    if (status == ENGINE_RESULT_OK) { status = init_backends(app); }
    if (status == ENGINE_RESULT_OK) { status = platform_window_create(&app->platform_vt, app->platform_backend, &win_cfg, &app->window); }
    if (status == ENGINE_RESULT_OK) { status = audio_engine_create(allocator, &app->audio_vt, app->audio_backend, &audio_spec, &app->audio_engine); }
    if (status == ENGINE_RESULT_OK) { engine_bootstrap_apply_audio_config(&app->bootstrap, app->audio_engine); }
    if (status == ENGINE_RESULT_OK) { status = engine_bootstrap_create_input(&app->bootstrap, allocator, app->is_headless, ENGINE_APP_CONFIG_URI_INPUT, &app->input_mgr); }
    if (status == ENGINE_RESULT_OK) {
        ClockSourceVTable clock_vt = {engine_clock_now_ticks, engine_clock_frequency};
        status = clock_source_init(&app->clock, &clock_vt, &app->window);
    }
    if (status == ENGINE_RESULT_OK) {
        EngineAppPacerConfig pacer_cfg = {0};
        pacer_cfg.frame_limit_hz = ENGINE_APP_PACER_HZ_UNLIMITED;
        pacer_cfg.vsync_enabled = win_cfg.vsync;
        pacer_cfg.presentation_handles_pacing = win_cfg.vsync;
        pacer_cfg.is_headless = app->is_headless;
        pacer_cfg.headless_frame_limit = ENGINE_APP_HEADLESS_MAX_FRAMES;
        status = engine_app_pacer_init(&app->pacer, &app->clock, &pacer_cfg);
    }
    if (status == ENGINE_RESULT_OK) { status = time_accumulator_init(&app->time_accum, &time_cfg); }
    if (status == ENGINE_RESULT_OK) { status = camera_controller_2d_init(&app->camera_ctrl, vec2_zero(), CAMERA_DEFAULT_ORTHO_SIZE, CAMERA_DEFAULT_ASPECT_RATIO); }
    if (status == ENGINE_RESULT_OK) { status = editor_overlay_create(allocator, win_cfg.width, win_cfg.height, &app->editor_overlay); }
    return status;
}

static EngineResult load_startup_scene(EngineApp *app, int argc, char **argv)
{
    const char *scene_arg = engine_bootstrap_get_arg_value(argc, argv, ENGINE_APP_FLAG_SCENE);
    if (scene_arg != NULL) {
        return scene_json_loader_load_vfs(
            &app->subsystems.ecs, app->subsystems.transform_type, app->subsystems.sprite_type,
            &app->bootstrap.vfs, string_view_from_cstr(scene_arg), app->allocator);
    }
    if (!app->is_headless) {
        StringView cfg_scene = string_view_empty();
        if (app->bootstrap.config_store != NULL) {
            engine_result_ignore(config_store_get_string(app->bootstrap.config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_INIT_SCENE), &cfg_scene));
        }
        StringView uris[] = {
            string_view_from_cstr(ENGINE_APP_URI_MAIN_SCENE),
            string_view_from_cstr(ENGINE_APP_URI_AUTOSAVE_SCENE),
            cfg_scene
        };
        for (size_t i = INDEX_FIRST; i < sizeof(uris) / sizeof(uris[INDEX_FIRST]); i += INDEX_STEP) {
            if (uris[i].length_bytes == SIZE_ZERO) { continue; }
            EngineResult s = scene_json_loader_load_vfs(
                &app->subsystems.ecs, app->subsystems.transform_type, app->subsystems.sprite_type,
                &app->bootstrap.vfs, uris[i], app->allocator);
            if (s == ENGINE_RESULT_OK || s == ENGINE_RESULT_ERR_OUT_OF_MEMORY) {
                return s;
            }
        }
    }
    if (game_module_get_active(&app->game_modules) != NULL) {
        return game_module_init_active(&app->game_modules);
    }
    return ENGINE_RESULT_OK;
}

EngineResult engine_app_create(Allocator *allocator, int argc, char **argv, EngineApp **out_app)
{
    if (allocator == NULL || out_app == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_app = NULL;
    EngineApp *app = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(EngineApp), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&app);
    if (status != ENGINE_RESULT_OK) { return status; }
    app->allocator = allocator;
    app->is_headless = engine_bootstrap_check_arg_flag(argc, argv, ENGINE_APP_FLAG_HEADLESS);
    status = engine_bootstrap_init(&app->bootstrap, allocator, app->is_headless);
    if (status == ENGINE_RESULT_OK) { status = init_subsystems(app, allocator); }
    if (status == ENGINE_RESULT_OK) { status = load_startup_scene(app, argc, argv); }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(engine_app_destroy(app));
        return status;
    }
    if (engine_bootstrap_check_arg_flag(argc, argv, ENGINE_APP_FLAG_EDITOR) && app->editor_overlay != NULL) {
        editor_overlay_set_active(app->editor_overlay, true);
    }
    app->is_running = true;
    *out_app = app;
    return ENGINE_RESULT_OK;
}

EngineResult engine_app_destroy(EngineApp *app)
{
    if (app == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = app->allocator;
    if (app->editor_pixels != NULL) {
        engine_result_ignore(allocator_free(allocator, app->editor_pixels, (size_t)app->editor_px_w * (size_t)app->editor_px_h * sizeof(uint32_t)));
    }
    if (app->editor_overlay != NULL) { engine_result_ignore(editor_overlay_destroy(app->editor_overlay)); }
    engine_result_ignore(engine_subsystems_cleanup(&app->subsystems));
    engine_result_ignore(input_manager_destroy(app->input_mgr));
    engine_result_ignore(audio_engine_destroy(app->audio_engine));
    if (app->window.is_open) { engine_result_ignore(platform_window_destroy(&app->window)); }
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
    if (platform_window_poll_events(&app->window, events, ENGINE_APP_EVENT_QUEUE_CAPACITY, &event_count) != ENGINE_RESULT_OK) { return; }
    for (size_t idx = INDEX_FIRST; idx < event_count; idx += INDEX_STEP) {
        const PlatformEvent *ev = &events[idx];
        if (ev->type == PLATFORM_EVENT_WINDOW_CLOSE) {
            app->is_running = false;
        } else if (ev->type == PLATFORM_EVENT_WINDOW_RESIZED && ev->data.window.width > U32_ZERO && ev->data.window.height > U32_ZERO) {
            app->window.config.width = ev->data.window.width;
            app->window.config.height = ev->data.window.height;
        } else if (ev->type == PLATFORM_EVENT_KEY_DOWN) {
            engine_result_ignore(editor_overlay_handle_key_down(app->editor_overlay, (uint32_t)ev->data.key.scancode));
        } else if (ev->type == PLATFORM_EVENT_MOUSE_MOTION && editor_overlay_is_active(app->editor_overlay)) {
            editor_overlay_handle_mouse_motion(app->editor_overlay, ev->data.mouse_motion.x, ev->data.mouse_motion.y);
        } else if ((ev->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN || ev->type == PLATFORM_EVENT_MOUSE_BUTTON_UP) && editor_overlay_is_active(app->editor_overlay)) {
            editor_overlay_handle_mouse_button(app->editor_overlay, (uint32_t)ev->data.mouse_button.button, ev->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN, ev->data.mouse_button.x, ev->data.mouse_button.y);
        }
        input_manager_process_event(app->input_mgr, ev);
    }
}

EngineResult engine_app_run(EngineApp *app)
{
    if (app == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    while (app->is_running && engine_app_pacer_is_running(&app->pacer)) {
        double delta_sec = engine_app_pacer_begin_frame(&app->pacer);
        engine_result_ignore(frame_arena_begin_frame(&app->subsystems.frame_arena));
        process_frame_events(app);
        if (!app->is_running) { break; }
        engine_result_ignore(time_accumulator_update(&app->time_accum, delta_sec));
        while (time_accumulator_consume_step(&app->time_accum)) {
            float step_dt = (float)time_accumulator_fixed_dt(&app->time_accum);
            engine_result_ignore(render_interpolation_pre_step(&app->subsystems.render_interp, &app->subsystems.ecs, app->subsystems.transform_type));
            engine_result_ignore(game_module_update_active(&app->game_modules, step_dt));
            engine_result_ignore(physics_ecs_bridge_step_2d(&app->subsystems.world2d, &app->subsystems.ecs, app->subsystems.transform_type, step_dt));
            engine_result_ignore(physics_ecs_bridge_step_3d(&app->subsystems.world3d, &app->subsystems.ecs, app->subsystems.transform_type, step_dt));
            input_manager_consume_step(app->input_mgr);
            engine_result_ignore(render_interpolation_post_step(&app->subsystems.render_interp, &app->subsystems.ecs, app->subsystems.transform_type));
        }
        engine_result_ignore(ecs_transform_system_update(&app->subsystems.ecs, app->subsystems.transform_type));
        Transform3D cam_tf = {0};
        CameraComponent cam_comp = {0};
        engine_result_ignore(camera_controller_2d_update(&app->camera_ctrl, (float)delta_sec, &cam_tf, &cam_comp));
        audio_engine_update(app->audio_engine);
        if (editor_overlay_is_active(app->editor_overlay)) {
            present_custom_frame(app, true);
        } else if (game_module_get_active(&app->game_modules) != NULL) {
            engine_result_ignore(game_module_render_active(&app->game_modules));
        } else {
            present_custom_frame(app, false);
        }
        engine_app_pacer_end_frame(&app->pacer, &app->window);
        if (!engine_app_pacer_is_running(&app->pacer)) { app->is_running = false; }
    }
    return ENGINE_RESULT_OK;
}

bool engine_app_is_running(const EngineApp *app) { return (app != NULL) && app->is_running; }
CameraController2D *engine_app_get_camera_controller(EngineApp *app) { return (app != NULL) ? &app->camera_ctrl : NULL; }
EditorOverlay *engine_app_get_editor_overlay(EngineApp *app) { return (app != NULL) ? app->editor_overlay : NULL; }
GameModuleRegistry *engine_app_get_game_modules(EngineApp *app) { return (app != NULL) ? &app->game_modules : NULL; }

int engine_app_main(int argc, char **argv)
{
    OsMemoryBackend os_mem = {0};
    Allocator *allocator = NULL;
    EngineApp *app = NULL;
    if (os_memory_backend_init(&os_mem, &allocator) != ENGINE_RESULT_OK || engine_app_create(allocator, argc, argv, &app) != ENGINE_RESULT_OK) { return EXIT_CODE_FAILURE; }
    EngineResult status = engine_app_run(app);
    engine_result_ignore(engine_app_destroy(app));
    return (status == ENGINE_RESULT_OK) ? EXIT_CODE_SUCCESS : EXIT_CODE_FAILURE;
}
