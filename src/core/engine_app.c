#include "core/engine_app.h"
#include <string.h>
#include "audio/audio_engine.h"
#include "audio/backend_mock/mock_audio_backend.h"
#include "audio/backend_sdl3/sdl3_audio_backend.h"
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
#include "game/dungeon_game.h"
#include "game/dungeon_scene_bridge.h"
#include "game/dungeon_view.h"
#include "game/fps_game_module.h"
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
    bool is_dungeon_scene;
    PlatformWindow window;
    void *platform_backend;
    void *audio_backend;
    PlatformBackendVTable platform_vt;
    AudioBackendVTable audio_vt;
    InputManager *input_mgr;
    AudioEngine *audio_engine;
    EngineAppPacer pacer;
    TimeAccumulator time_accum;
    CameraController2D camera_ctrl;
    EngineBootstrap bootstrap;
    EngineSubsystems subsystems;
    GameModuleRegistry game_modules;
    DungeonGame *dungeon_game;
    DungeonView *dungeon_view;
    FpsGameModule *fps_mod;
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
        engine_subsystems_render_2d_frame(&app->subsystems, app->editor_pixels, w, h);
    }
    engine_result_ignore(platform_window_present_framebuffer(&app->window, app->editor_pixels, w, h));
}

static EngineResult dungeon_mod_init(void *user_data) { (void)user_data; return ENGINE_RESULT_OK; }
static void dungeon_mod_shutdown(void *user_data) { (void)user_data; }

static EngineResult dungeon_mod_update(void *user_data, float delta_time)
{
    EngineApp *app = (EngineApp *)user_data;
    if (app == NULL) { return ENGINE_RESULT_OK; }
    if (!app->is_dungeon_scene) {
        engine_subsystems_step_2d_from_input(&app->subsystems, input_manager_device_state(app->input_mgr), delta_time);
        return ENGINE_RESULT_OK;
    }
    if (app->dungeon_game != NULL) {
        engine_result_ignore(dungeon_game_handle_input(app->dungeon_game, input_manager_device_state(app->input_mgr)));
        engine_result_ignore(dungeon_game_update(app->dungeon_game, delta_time));
        if (dungeon_menu_is_quit_requested(dungeon_game_get_menu_const(app->dungeon_game))) { app->is_running = false; }
    }
    return ENGINE_RESULT_OK;
}

static EngineResult dungeon_mod_render(void *user_data)
{
    EngineApp *app = (EngineApp *)user_data;
    if (app == NULL) { return ENGINE_RESULT_OK; }
    if (!app->is_dungeon_scene) {
        present_custom_frame(app, false);
        return ENGINE_RESULT_OK;
    }
    if (app->dungeon_view == NULL || app->dungeon_game == NULL) { return ENGINE_RESULT_OK; }
    return dungeon_view_render(app->dungeon_view, app->dungeon_game, &app->window, (float)ENGINE_APP_FIXED_DT_SECONDS);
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

static EngineResult init_subsystems(EngineApp *app, Allocator *allocator)
{
    AudioSpec audio_spec = audio_spec_default();
    TimeAccumulatorConfig time_cfg = {ENGINE_APP_FIXED_DT_SECONDS, ENGINE_APP_MAX_FRAME_CLAMP_SECONDS, ENGINE_APP_TIME_SCALE_DEFAULT};
    PlatformWindowConfig win_cfg = platform_window_config_default();
    memcpy(win_cfg.title_utf8, ENGINE_APP_TITLE_DEFAULT, sizeof(ENGINE_APP_TITLE_DEFAULT));
    engine_bootstrap_apply_app_config(&app->bootstrap, &time_cfg, &win_cfg);
    EngineResult status = engine_subsystems_init(&app->subsystems, allocator, NULL);
    if (status == ENGINE_RESULT_OK) { status = init_backends(app); }
    if (status == ENGINE_RESULT_OK) { status = platform_window_create(&app->platform_vt, app->platform_backend, &win_cfg, &app->window); }
    if (status == ENGINE_RESULT_OK) { status = audio_engine_create(allocator, &app->audio_vt, app->audio_backend, &audio_spec, &app->audio_engine); }
    if (status == ENGINE_RESULT_OK) { engine_bootstrap_apply_audio_config(&app->bootstrap, app->audio_engine); }
    if (status == ENGINE_RESULT_OK) { status = engine_bootstrap_create_input(&app->bootstrap, allocator, app->is_headless, ENGINE_APP_CONFIG_URI_INPUT, &app->input_mgr); }
    if (status == ENGINE_RESULT_OK) { status = engine_app_pacer_init(&app->pacer, app->is_headless, ENGINE_APP_HEADLESS_MAX_FRAMES); }
    if (status == ENGINE_RESULT_OK) { status = time_accumulator_init(&app->time_accum, &time_cfg); }
    if (status == ENGINE_RESULT_OK) { status = camera_controller_2d_init(&app->camera_ctrl, vec2_zero(), CAMERA_DEFAULT_ORTHO_SIZE, CAMERA_DEFAULT_ASPECT_RATIO); }
    uint64_t seed = (!app->is_headless && app->pacer.prev_ticks != U64_ZERO) ? app->pacer.prev_ticks : DUNGEON_GEN_DEFAULT_SEED;
    if (status == ENGINE_RESULT_OK) { status = dungeon_game_create(allocator, seed, &app->dungeon_game); }
    if (status == ENGINE_RESULT_OK) { status = dungeon_view_create(allocator, DUNGEON_VIEW_WIDTH, DUNGEON_VIEW_HEIGHT, &app->dungeon_view); }
    if (status == ENGINE_RESULT_OK) { status = editor_overlay_create(allocator, win_cfg.width, win_cfg.height, &app->editor_overlay); }
    if (status == ENGINE_RESULT_OK) {
        GameModuleDesc desc = {ENGINE_APP_MODULE_NAME_DUNGEON, ENGINE_APP_MODULE_VER_MAJOR, ENGINE_APP_MODULE_VER_MINOR, app, {dungeon_mod_init, dungeon_mod_update, dungeon_mod_render, dungeon_mod_shutdown}};
        engine_result_ignore(game_module_registry_init(&app->game_modules));
        engine_result_ignore(game_module_register(&app->game_modules, &desc));
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_game_module_create(allocator, &app->window, app->input_mgr, &app->fps_mod);
        if (status == ENGINE_RESULT_OK) {
            GameModuleDesc fps_desc = {0};
            engine_result_ignore(fps_game_module_get_desc(app->fps_mod, &fps_desc));
            engine_result_ignore(game_module_register(&app->game_modules, &fps_desc));
        }
    }
    return status;
}

static EngineResult load_startup_scene(EngineApp *app, int argc, char **argv, Allocator *allocator)
{
    app->is_dungeon_scene = true;
    const char *scene_arg = engine_bootstrap_get_arg_value(argc, argv, ENGINE_APP_FLAG_SCENE);
    if (scene_arg != NULL && app->dungeon_game != NULL) {
        EngineResult r = dungeon_scene_bridge_load_ecs_vfs(&app->subsystems.ecs, app->subsystems.transform_type, app->subsystems.sprite_type, app->dungeon_game, &app->bootstrap.vfs, string_view_from_cstr(scene_arg), allocator, &app->is_dungeon_scene);
        if (!app->is_dungeon_scene && app->fps_mod != NULL) { engine_result_ignore(game_module_set_active(&app->game_modules, FPS_MODULE_NAME)); }
        engine_result_ignore(game_module_init_active(&app->game_modules));
        return r;
    }
    if (!app->is_headless && app->dungeon_game != NULL) {
        StringView cfg_scene = string_view_empty();
        if (app->bootstrap.config_store != NULL) {
            engine_result_ignore(config_store_get_string(app->bootstrap.config_store, string_view_from_cstr(ENGINE_APP_CFG_KEY_INIT_SCENE), &cfg_scene));
        }
        StringView uris[] = {string_view_from_cstr(ENGINE_APP_URI_MAIN_SCENE), string_view_from_cstr(ENGINE_APP_URI_AUTOSAVE_SCENE), cfg_scene, string_view_from_cstr(ENGINE_APP_URI_DUNGEON_SCENE)};
        for (size_t i = INDEX_FIRST; i < sizeof(uris) / sizeof(uris[INDEX_FIRST]); i += INDEX_STEP) {
            if (uris[i].length_bytes == SIZE_ZERO) { continue; }
            EngineResult s = dungeon_scene_bridge_load_ecs_vfs(&app->subsystems.ecs, app->subsystems.transform_type, app->subsystems.sprite_type, app->dungeon_game, &app->bootstrap.vfs, uris[i], allocator, &app->is_dungeon_scene);
            if (s == ENGINE_RESULT_OK || s == ENGINE_RESULT_ERR_OUT_OF_MEMORY) {
                if (!app->is_dungeon_scene && app->fps_mod != NULL) { engine_result_ignore(game_module_set_active(&app->game_modules, FPS_MODULE_NAME)); }
                engine_result_ignore(game_module_init_active(&app->game_modules));
                return s;
            }
        }
    }
    engine_result_ignore(game_module_init_active(&app->game_modules));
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
    if (status == ENGINE_RESULT_OK) { status = load_startup_scene(app, argc, argv, allocator); }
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
    game_module_shutdown_active(&app->game_modules);
    if (app->fps_mod != NULL) { engine_result_ignore(fps_game_module_destroy(app->fps_mod)); }
    if (app->editor_pixels != NULL) {
        engine_result_ignore(allocator_free(allocator, app->editor_pixels, (size_t)app->editor_px_w * (size_t)app->editor_px_h * sizeof(uint32_t)));
    }
    if (app->editor_overlay != NULL) { engine_result_ignore(editor_overlay_destroy(app->editor_overlay)); }
    if (app->dungeon_view != NULL) { engine_result_ignore(dungeon_view_destroy(app->dungeon_view)); }
    if (app->dungeon_game != NULL) { engine_result_ignore(dungeon_game_destroy(app->dungeon_game)); }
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
        } else if (ev->type == PLATFORM_EVENT_KEY_DOWN && !editor_overlay_handle_key_down(app->editor_overlay, (uint32_t)ev->data.key.scancode) && app->dungeon_game != NULL && app->is_dungeon_scene) {
            dungeon_menu_handle_key_down(dungeon_game_get_menu(app->dungeon_game), (uint32_t)ev->data.key.scancode);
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
            engine_result_ignore(game_module_update_active(&app->game_modules, (float)ENGINE_APP_FIXED_DT_SECONDS));
            engine_result_ignore(physics_ecs_bridge_step_2d(&app->subsystems.world2d, &app->subsystems.ecs, app->subsystems.transform_type, (float)ENGINE_APP_FIXED_DT_SECONDS));
            engine_result_ignore(physics_ecs_bridge_step_3d(&app->subsystems.world3d, &app->subsystems.ecs, app->subsystems.transform_type, (float)ENGINE_APP_FIXED_DT_SECONDS));
            input_manager_new_frame(app->input_mgr);
        }
        engine_result_ignore(ecs_transform_system_update(&app->subsystems.ecs, app->subsystems.transform_type));
        Transform3D cam_tf = {0};
        CameraComponent cam_comp = {0};
        engine_result_ignore(camera_controller_2d_update(&app->camera_ctrl, (float)delta_sec, &cam_tf, &cam_comp));
        audio_engine_update(app->audio_engine);
        if (editor_overlay_is_active(app->editor_overlay)) {
            present_custom_frame(app, true);
        } else {
            engine_result_ignore(game_module_render_active(&app->game_modules));
        }
        engine_app_pacer_end_frame(&app->pacer, &app->window);
        if (!engine_app_pacer_is_running(&app->pacer)) { app->is_running = false; }
    }
    return ENGINE_RESULT_OK;
}

bool engine_app_is_running(const EngineApp *app) { return (app != NULL) && app->is_running; }
CameraController2D *engine_app_get_camera_controller(EngineApp *app) { return (app != NULL) ? &app->camera_ctrl : NULL; }
DungeonGame *engine_app_get_dungeon_game(EngineApp *app) { return (app != NULL) ? app->dungeon_game : NULL; }
DungeonView *engine_app_get_dungeon_view(EngineApp *app) { return (app != NULL) ? app->dungeon_view : NULL; }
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
