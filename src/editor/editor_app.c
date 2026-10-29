#include "editor/editor_app.h"
#include <string.h>
#include <time.h>
#include "core/clock_defs.h"
#include "core/clock_source.h"
#include "core/core_defs.h"
#include "core/string_view.h"
#include "core/time_accumulator.h"
#include "input/input_manager.h"
#include "memory/memory_defs.h"
#include "memory/os_memory_backend.h"
#include "platform/backend_mock/mock_platform_backend.h"
#include "platform/backend_sdl3/sdl3_platform_backend.h"
#include "platform/platform_window.h"

struct EditorApp {
    Allocator *allocator;
    bool is_running;
    bool is_headless;
    size_t headless_frame_limit;
    size_t headless_frames_run;
    PlatformWindow window;
    void *platform_backend;
    PlatformBackendVTable platform_vt;
    InputManager *input_mgr;
    ClockSource clock;
    TimeAccumulator time_accum;
    EditorOverlay *overlay;
    uint32_t *pixels;
    uint32_t width;
    uint32_t height;
};

static uint64_t editor_clock_now_ticks(void *user_data)
{
    struct timespec ts = {0};
    (void)user_data;
    if (timespec_get(&ts, TIME_UTC) == EDITOR_APP_TIME_FAILURE) {
        return CLOCK_TICKS_ZERO;
    }
    return ((uint64_t)ts.tv_sec * EDITOR_APP_NSEC_PER_SEC) + (uint64_t)ts.tv_nsec;
}

static uint64_t editor_clock_frequency(void *user_data)
{
    (void)user_data;
    return EDITOR_APP_NSEC_PER_SEC;
}

static bool editor_check_headless(int argc, char **argv)
{
    StringView headless_view = string_view_from_cstr(EDITOR_APP_FLAG_HEADLESS);
    if (argv == NULL || argc <= EDITOR_APP_ARGC_ZERO) {
        return false;
    }
    for (int idx = EDITOR_APP_ARG_START; idx < argc; idx += EDITOR_APP_ARG_STEP) {
        if (string_view_equals(string_view_from_cstr(argv[idx]), headless_view)) {
            return true;
        }
    }
    return false;
}

static EngineResult editor_init_subsystems(EditorApp *app, Allocator *allocator)
{
    ClockSourceVTable clock_vt = {editor_clock_now_ticks, editor_clock_frequency};
    TimeAccumulatorConfig time_cfg = {EDITOR_APP_FIXED_DT_SECONDS, EDITOR_APP_MAX_FRAME_CLAMP_SECONDS, EDITOR_APP_TIME_SCALE_DEFAULT};
    PlatformWindowConfig win_cfg = platform_window_config_default();
    win_cfg.width = EDITOR_APP_DEFAULT_WINDOW_WIDTH;
    win_cfg.height = EDITOR_APP_DEFAULT_WINDOW_HEIGHT;
    memcpy(win_cfg.title_utf8, EDITOR_APP_TITLE_DEFAULT, sizeof(EDITOR_APP_TITLE_DEFAULT));

    EngineResult s = app->is_headless ?
        mock_platform_backend_create(allocator, (MockPlatformBackend **)&app->platform_backend) :
        sdl3_platform_backend_create(allocator, (Sdl3PlatformBackend **)&app->platform_backend);
    app->platform_vt = app->is_headless ? mock_platform_backend_vtable() : sdl3_platform_backend_vtable();

    if (s == ENGINE_RESULT_OK) {
        s = platform_window_create(&app->platform_vt, app->platform_backend, &win_cfg, &app->window);
    }
    if (s == ENGINE_RESULT_OK) {
        s = input_manager_create(allocator, NULL, string_view_empty(), &app->input_mgr);
    }
    if (s == ENGINE_RESULT_OK) {
        s = clock_source_init(&app->clock, &clock_vt, NULL);
    }
    if (s == ENGINE_RESULT_OK) {
        s = time_accumulator_init(&app->time_accum, &time_cfg);
    }
    if (s == ENGINE_RESULT_OK) {
        s = editor_overlay_create(allocator, app->width, app->height, &app->overlay);
        if (s == ENGINE_RESULT_OK) {
            editor_overlay_set_active(app->overlay, true);
        }
    }
    if (s == ENGINE_RESULT_OK) {
        size_t fb_size = (size_t)app->width * (size_t)app->height * sizeof(uint32_t);
        s = allocator_alloc_zeroed(allocator, fb_size, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&app->pixels);
    }
    return s;
}

EngineResult editor_app_create(
    Allocator *allocator,
    int argc,
    char **argv,
    EditorApp **out_app)
{
    if (allocator == NULL || out_app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_app = NULL;
    EditorApp *app = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(EditorApp), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&app);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    app->allocator = allocator;
    app->width = EDITOR_APP_DEFAULT_WINDOW_WIDTH;
    app->height = EDITOR_APP_DEFAULT_WINDOW_HEIGHT;
    app->is_headless = editor_check_headless(argc, argv);
    app->headless_frame_limit = EDITOR_APP_HEADLESS_MAX_FRAMES;

    res = editor_init_subsystems(app, allocator);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(editor_app_destroy(app));
        return res;
    }
    app->is_running = true;
    *out_app = app;
    return ENGINE_RESULT_OK;
}

EngineResult editor_app_destroy(EditorApp *app)
{
    if (app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *alloc = app->allocator;
    if (app->pixels != NULL) {
        size_t fb_size = (size_t)app->width * (size_t)app->height * sizeof(uint32_t);
        engine_result_ignore(allocator_free(alloc, app->pixels, fb_size));
    }
    if (app->overlay != NULL) {
        engine_result_ignore(editor_overlay_destroy(app->overlay));
    }
    if (app->input_mgr != NULL) {
        engine_result_ignore(input_manager_destroy(app->input_mgr));
    }
    if (app->window.is_open) {
        engine_result_ignore(platform_window_destroy(&app->window));
    }
    if (app->platform_backend != NULL) {
        engine_result_ignore(app->is_headless ?
            mock_platform_backend_destroy((MockPlatformBackend *)app->platform_backend) :
            sdl3_platform_backend_destroy((Sdl3PlatformBackend *)app->platform_backend));
    }
    return allocator_free(alloc, app, sizeof(EditorApp));
}

static void editor_process_events(EditorApp *app)
{
    PlatformEvent events[EDITOR_APP_EVENT_QUEUE_CAPACITY] = {0};
    size_t event_count = SIZE_ZERO;

    input_manager_new_frame(app->input_mgr);
    if (platform_window_poll_events(&app->window, events, EDITOR_APP_EVENT_QUEUE_CAPACITY, &event_count) != ENGINE_RESULT_OK) {
        return;
    }
    for (size_t i = INDEX_FIRST; i < event_count; i += INDEX_STEP) {
        const PlatformEvent *ev = &events[i];
        if (ev->type == PLATFORM_EVENT_WINDOW_CLOSE) {
            app->is_running = false;
        } else if (ev->type == PLATFORM_EVENT_WINDOW_RESIZED) {
            uint32_t nw = ev->data.window.width;
            uint32_t nh = ev->data.window.height;
            if (nw >= EDITOR_APP_MIN_WINDOW_WIDTH && nh >= EDITOR_APP_MIN_WINDOW_HEIGHT &&
                (nw != app->width || nh != app->height)) {
                size_t old_sz = (size_t)app->width * (size_t)app->height * sizeof(uint32_t);
                size_t new_sz = (size_t)nw * (size_t)nh * sizeof(uint32_t);
                uint32_t *new_pixels = NULL;
                if (allocator_alloc_zeroed(app->allocator, new_sz, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&new_pixels) == ENGINE_RESULT_OK) {
                    if (app->pixels != NULL) {
                        engine_result_ignore(allocator_free(app->allocator, app->pixels, old_sz));
                    }
                    app->pixels = new_pixels;
                    app->width = nw;
                    app->height = nh;
                }
            }
        } else if (ev->type == PLATFORM_EVENT_KEY_DOWN) {
            editor_overlay_handle_key_down(app->overlay, (uint32_t)ev->data.key.scancode);
        } else if (ev->type == PLATFORM_EVENT_MOUSE_MOTION) {
            editor_overlay_handle_mouse_motion(app->overlay, ev->data.mouse_motion.x, ev->data.mouse_motion.y);
        } else if (ev->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN || ev->type == PLATFORM_EVENT_MOUSE_BUTTON_UP) {
            bool is_down = (ev->type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN);
            editor_overlay_handle_mouse_button(app->overlay, (uint32_t)ev->data.mouse_button.button, is_down, ev->data.mouse_button.x, ev->data.mouse_button.y);
        }
        input_manager_process_event(app->input_mgr, ev);
    }
}

EngineResult editor_app_run(EditorApp *app)
{
    if (app == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint64_t prev = clock_source_now_ticks(&app->clock);
    while (app->is_running) {
        uint64_t curr = clock_source_now_ticks(&app->clock);
        double delta = clock_source_elapsed_seconds(&app->clock, prev, curr);
        prev = curr;

        editor_process_events(app);
        if (!app->is_running) {
            break;
        }
        engine_result_ignore(time_accumulator_update(&app->time_accum, delta));
        while (time_accumulator_consume_step(&app->time_accum)) {
        }
        engine_result_ignore(editor_overlay_render(app->overlay, app->pixels, app->width, app->height));
        engine_result_ignore(platform_window_present_framebuffer(&app->window, app->pixels, app->width, app->height));

        if (app->is_headless) {
            app->headless_frames_run += SIZE_ONE;
            if (app->headless_frames_run >= app->headless_frame_limit) {
                app->is_running = false;
            }
        } else {
            double elapsed = clock_source_elapsed_seconds(&app->clock, curr, clock_source_now_ticks(&app->clock));
            if (elapsed < EDITOR_APP_FIXED_DT_SECONDS) {
                uint32_t ms = (uint32_t)((EDITOR_APP_FIXED_DT_SECONDS - elapsed) * EDITOR_APP_MS_PER_SECOND);
                if (ms >= EDITOR_APP_MIN_DELAY_MS) {
                    platform_window_delay_ms(&app->window, ms);
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}

bool editor_app_is_running(const EditorApp *app)
{
    return (app != NULL) && app->is_running;
}

EditorOverlay *editor_app_get_overlay(EditorApp *app)
{
    return (app != NULL) ? app->overlay : NULL;
}

int editor_app_main(int argc, char **argv)
{
    OsMemoryBackend os_mem = {0};
    Allocator *allocator = NULL;
    EditorApp *app = NULL;
    if (os_memory_backend_init(&os_mem, &allocator) != ENGINE_RESULT_OK ||
        editor_app_create(allocator, argc, argv, &app) != ENGINE_RESULT_OK) {
        return EXIT_CODE_FAILURE;
    }
    EngineResult status = editor_app_run(app);
    engine_result_ignore(editor_app_destroy(app));
    return (status == ENGINE_RESULT_OK) ? EXIT_CODE_SUCCESS : EXIT_CODE_FAILURE;
}
