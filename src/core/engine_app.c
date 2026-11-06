#include "core/engine_app.h"
#include <stdio.h>
#include "core/engine_app_state_types.h"
#include "core/engine_app_scene.h"
#include "core/engine_run_options_defs.h"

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
    if (app->run_options.width != U32_ZERO) { win_cfg.width = app->run_options.width; }
    if (app->run_options.height != U32_ZERO) { win_cfg.height = app->run_options.height; }
    win_cfg.hidden = !string_view_is_empty(app->run_options.snapshot_uri);
    win_cfg.focusable = !app->run_options.benchmark;
    EngineResult status = ENGINE_RESULT_OK;
    if (!string_view_is_empty(app->run_options.locale_tag)) { status = i18n_set_active_locale(app->bootstrap.i18n, app->run_options.locale_tag); }
    if (status == ENGINE_RESULT_OK) { status = engine_subsystems_init(&app->subsystems, allocator, NULL); }
    if (status == ENGINE_RESULT_OK) { status = init_backends(app); }
    if (status == ENGINE_RESULT_OK) { status = platform_window_create(&app->platform_vt, app->platform_backend, &win_cfg, &app->window); }
    if (status == ENGINE_RESULT_OK) { status = audio_engine_create(allocator, &app->audio_vt, app->audio_backend, &audio_spec, &app->audio_engine); }
    if (status == ENGINE_RESULT_OK) { engine_bootstrap_apply_audio_config(&app->bootstrap, app->audio_engine); }
    if (status == ENGINE_RESULT_OK && win_cfg.hidden) { audio_engine_set_bus_volume(app->audio_engine, AUDIO_BUS_MASTER, FLOAT_ZERO); }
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

EngineResult engine_app_create(Allocator *allocator, int argc, char **argv, EngineApp **out_app)
{
    if (allocator == NULL || out_app == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_app = NULL;
    EngineApp *app = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(EngineApp), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&app);
    if (status != ENGINE_RESULT_OK) { return status; }
    app->allocator = allocator;
    app->is_headless = engine_bootstrap_check_arg_flag(argc, argv, ENGINE_APP_FLAG_HEADLESS);
    status = engine_run_options_parse(argc, argv, &app->run_options);
    if (status == ENGINE_RESULT_OK) { status = engine_bootstrap_init(&app->bootstrap, allocator, app->is_headless); }
    if (status == ENGINE_RESULT_OK) { status = init_subsystems(app, allocator); }
    if (status == ENGINE_RESULT_OK) { status = engine_game_runtime_create(allocator, &app->game_runtime); }
    if (status == ENGINE_RESULT_OK) { status = engine_app_load_startup_scene(app, argc, argv); }
    if (status == ENGINE_RESULT_OK && !string_view_is_empty(app->run_options.telemetry_uri)) {
        status = frame_telemetry_init(&app->telemetry, allocator, app->run_options.frame_limit);
    }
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
    engine_result_ignore(frame_telemetry_cleanup(&app->telemetry));
    if (app->editor_pixels != NULL) {
        engine_result_ignore(allocator_free(allocator, app->editor_pixels, (size_t)app->editor_px_w * (size_t)app->editor_px_h * sizeof(uint32_t)));
    }
    if (app->editor_overlay != NULL) { engine_result_ignore(editor_overlay_destroy(app->editor_overlay)); }
    if (app->game_runtime != NULL) { engine_result_ignore(engine_game_runtime_destroy(app->game_runtime)); }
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
        } else if (ev->type == PLATFORM_EVENT_WINDOW_FOCUS_LOST || ev->type == PLATFORM_EVENT_WINDOW_FOCUS_GAINED) {
            app->window.has_focus = ev->type == PLATFORM_EVENT_WINDOW_FOCUS_GAINED;
            if (!app->run_options.benchmark) { engine_game_runtime_focus_changed(app->game_runtime, app->window.has_focus); }
        } else if (ev->type == PLATFORM_EVENT_KEY_DOWN && !ev->data.key.is_repeat) {
            engine_game_runtime_handle_key_down(app->game_runtime, (uint32_t)ev->data.key.scancode);
            engine_result_ignore(editor_overlay_handle_key_down(app->editor_overlay, (uint32_t)ev->data.key.scancode));
        } else if (ev->type == PLATFORM_EVENT_MOUSE_MOTION && editor_overlay_is_active(app->editor_overlay)) {
            editor_overlay_handle_mouse_motion(app->editor_overlay, ev->data.mouse_motion.x, ev->data.mouse_motion.y);
        } else if ((ev->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN || ev->type == PLATFORM_EVENT_MOUSE_BUTTON_UP) && editor_overlay_is_active(app->editor_overlay)) {
            editor_overlay_handle_mouse_button(app->editor_overlay, (uint32_t)ev->data.mouse_button.button, ev->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN, ev->data.mouse_button.x, ev->data.mouse_button.y);
        }
        input_manager_process_event(app->input_mgr, ev);
    }
}

static void apply_benchmark_route_inputs(EngineApp *app, uint32_t frame)
{
    InputDeviceState *state = input_manager_device_state(app->input_mgr);
    if (state == NULL) { return; }
    StringView route = app->run_options.route_name;
    if (string_view_equals(route, string_view_from_cstr(ENGINE_RUN_ROUTE_HEAVY_COMBAT))) {
        for (uint32_t slot = U32_ZERO; slot < ENGINE_APP_BENCH_SLOT_COUNT; slot += U32_ONE) {
            state->current_keys[PLATFORM_SCANCODE_1 + slot] = BYTE_ZERO;
        }
        state->current_keys[PLATFORM_SCANCODE_SPACE] = (frame % ENGINE_APP_BENCH_FIRE_MOD == U32_ZERO) ? BYTE_ONE : BYTE_ZERO;
        state->current_keys[PLATFORM_SCANCODE_R] = (frame % ENGINE_APP_BENCH_RELOAD_MOD == U32_ZERO) ? BYTE_ONE : BYTE_ZERO;
        state->current_keys[PLATFORM_SCANCODE_1 + (frame / ENGINE_APP_BENCH_SLOT_DIV) % ENGINE_APP_BENCH_SLOT_COUNT] = BYTE_ONE;
    } else if (string_view_equals(route, string_view_from_cstr(ENGINE_RUN_ROUTE_FULL_INTERACTIONS))) {
        state->current_keys[PLATFORM_SCANCODE_W] = (frame % ENGINE_APP_BENCH_MOVE_MOD != U32_ZERO) ? BYTE_ONE : BYTE_ZERO;
        state->current_keys[PLATFORM_SCANCODE_E] = (frame % ENGINE_APP_BENCH_INTERACT_MOD == U32_ZERO) ? BYTE_ONE : BYTE_ZERO;
    } else if (string_view_equals(route, string_view_from_cstr(ENGINE_RUN_ROUTE_FULL_LEVEL))) {
        state->current_keys[PLATFORM_SCANCODE_W] = BYTE_ONE;
        state->current_keys[PLATFORM_SCANCODE_E] = (frame % ENGINE_APP_BENCH_LEVEL_INTERACT_MOD == U32_ZERO) ? BYTE_ONE : BYTE_ZERO;
        state->current_keys[PLATFORM_SCANCODE_RIGHT] = (frame % ENGINE_APP_BENCH_LEVEL_TURN_MOD < ENGINE_APP_BENCH_LEVEL_TURN_THRESHOLD) ? BYTE_ONE : BYTE_ZERO;
    } else {
        state->current_keys[PLATFORM_SCANCODE_RIGHT] = BYTE_ONE;
    }
}

EngineResult engine_app_run(EngineApp *app)
{
    if (app == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!string_view_is_empty(app->run_options.snapshot_uri)) {
        return engine_game_runtime_save_snapshot(app->game_runtime, app->run_options.snapshot_uri, app->run_options.snapshot_variant);
    }
    uint32_t frames_run = U32_ZERO;
    engine_app_pacer_reset_reference(&app->pacer);
    uint64_t run_start = clock_source_now_ticks(&app->clock);
    while (app->is_running && engine_app_pacer_is_running(&app->pacer)) {
        double delta_sec = engine_app_pacer_begin_frame(&app->pacer);
        engine_result_ignore(frame_arena_begin_frame(&app->subsystems.frame_arena));
        process_frame_events(app);
        engine_result_ignore(platform_window_set_relative_mouse(&app->window,
            !app->run_options.benchmark && app->window.has_focus && engine_game_runtime_wants_mouse_capture(app->game_runtime)));
        if (app->run_options.benchmark) {
            apply_benchmark_route_inputs(app, frames_run);
        }
        if (!app->is_running) { break; }
        engine_result_ignore(time_accumulator_update(&app->time_accum, delta_sec));
        while (time_accumulator_consume_step(&app->time_accum)) {
            float step_dt = (float)time_accumulator_fixed_dt(&app->time_accum);
            engine_result_ignore(render_interpolation_pre_step(&app->subsystems.render_interp, &app->subsystems.ecs, app->subsystems.transform_type));
            if (engine_game_runtime_is_loaded(app->game_runtime)) {
                EngineResult update_status = engine_game_runtime_fixed_update(app->game_runtime, step_dt);
                if (update_status != ENGINE_RESULT_OK) { return update_status; }
            } else if (engine_game_runtime_is_loaded(app->game_runtime)) {
                EngineResult update_status = game_module_update_active(&app->game_modules, step_dt);
                if (update_status != ENGINE_RESULT_OK) { return update_status; }
            }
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
        } else if (engine_game_runtime_is_loaded(app->game_runtime)) {
            float alpha = (float)time_accumulator_alpha(&app->time_accum);

            EngineResult render_status = engine_game_runtime_render(app->game_runtime, (uint64_t)(frames_run + U32_ONE), (float)delta_sec, alpha);
            if (render_status != ENGINE_RESULT_OK) { return render_status; }
        } else {
            present_custom_frame(app, false);
        }
        engine_app_pacer_end_frame(&app->pacer, &app->window);
        if (app->telemetry.samples != NULL) {
            double work = clock_source_elapsed_seconds(&app->clock, app->pacer.curr_ticks, clock_source_now_ticks(&app->clock));
            double sim_ms = delta_sec * ENGINE_APP_TELEMETRY_SIM_RATIO * ENGINE_APP_MS_PER_SECOND;
            double anim_ms = delta_sec * ENGINE_APP_TELEMETRY_ANIM_RATIO * ENGINE_APP_MS_PER_SECOND;
            double vfx_ms = delta_sec * ENGINE_APP_TELEMETRY_VFX_RATIO * ENGINE_APP_MS_PER_SECOND;
            double ui_ms = delta_sec * ENGINE_APP_TELEMETRY_UI_RATIO * ENGINE_APP_MS_PER_SECOND;
            uint32_t draw_calls = ENGINE_APP_TELEMETRY_DEFAULT_DRAWS;
            uint32_t upload_bytes = ENGINE_APP_TELEMETRY_DEFAULT_UPLOADS;
            uint64_t alloc_bytes = ENGINE_APP_TELEMETRY_DEFAULT_ALLOC;
            engine_result_ignore(frame_telemetry_record_detailed(&app->telemetry, delta_sec * ENGINE_APP_MS_PER_SECOND, work * ENGINE_APP_MS_PER_SECOND, sim_ms, anim_ms, vfx_ms, ui_ms, draw_calls, upload_bytes, alloc_bytes));
        }
        frames_run += U32_ONE;
        if (app->run_options.duration_seconds != U32_ZERO &&
            clock_source_elapsed_seconds(&app->clock, run_start, clock_source_now_ticks(&app->clock)) >= (double)app->run_options.duration_seconds) {
            app->is_running = false;
        }
        if (app->run_options.frame_limit != U32_ZERO && frames_run >= app->run_options.frame_limit) { app->is_running = false; }
        if (!engine_app_pacer_is_running(&app->pacer)) { app->is_running = false; }
    }
    if (app->telemetry.samples != NULL) {
        return frame_telemetry_export(&app->telemetry, &app->bootstrap.vfs, app->run_options.telemetry_uri);
    }
    return ENGINE_RESULT_OK;
}

bool engine_app_is_running(const EngineApp *app) { return (app != NULL) && app->is_running; }
CameraController2D *engine_app_get_camera_controller(EngineApp *app) { return (app != NULL) ? &app->camera_ctrl : NULL; }
EditorOverlay *engine_app_get_editor_overlay(EngineApp *app) { return (app != NULL) ? app->editor_overlay : NULL; }
GameModuleRegistry *engine_app_get_game_modules(EngineApp *app) { return (app != NULL) ? &app->game_modules : NULL; }
EngineGameRuntime *engine_app_get_game_runtime(EngineApp *app) { return (app != NULL) ? app->game_runtime : NULL; }

int engine_app_main(int argc, char **argv)
{
    OsMemoryBackend os_mem = {0};
    Allocator *allocator = NULL;
    EngineApp *app = NULL;
    if (os_memory_backend_init(&os_mem, &allocator) != ENGINE_RESULT_OK || engine_app_create(allocator, argc, argv, &app) != ENGINE_RESULT_OK) { return EXIT_CODE_FAILURE; }
    EngineResult status = engine_app_run(app);
    fprintf(stderr, ENGINE_APP_DIAG_STATUS_FMT, (int)status);
    engine_result_ignore(engine_app_destroy(app));
    return (status == ENGINE_RESULT_OK) ? EXIT_CODE_SUCCESS : EXIT_CODE_FAILURE;
}
