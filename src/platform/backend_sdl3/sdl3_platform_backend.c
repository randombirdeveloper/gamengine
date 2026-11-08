#include "platform/backend_sdl3/sdl3_platform_backend.h"
#include <SDL3/SDL.h>
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "platform/backend_sdl3/sdl3_event_translator.h"
#include "platform/platform_defs.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_framebuffer.h"

struct Sdl3PlatformBackend {
    Allocator *allocator;
    SDL_Window *sdl_window;
    SdlGpuFramebuffer *presenter;
    bool initialized;
};

static EngineResult sdl3_vtable_init(void *user_data)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    if (b == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!b->initialized) {
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE; }
        b->initialized = true;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_vtable_shutdown(void *user_data)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    if (b == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (b->initialized) {
        if (b->presenter != NULL) {
            engine_result_ignore(sdl_gpu_framebuffer_destroy(b->presenter));
            b->presenter = NULL;
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
        b->initialized = false;
    }
    return ENGINE_RESULT_OK;
}

static void sdl3_apply_window_icon(SDL_Window *window)
{
    uint32_t pixels[PLATFORM_ICON_DIM * PLATFORM_ICON_DIM];
    for (int y = I32_ZERO; y < PLATFORM_ICON_DIM; y += (int)U32_ONE) {
        for (int x = I32_ZERO; x < PLATFORM_ICON_DIM; x += (int)U32_ONE) {
            int dx = x - PLATFORM_ICON_CENTER, dy = y - PLATFORM_ICON_CENTER;
            int r2 = dx * dx + dy * dy;
            int adx = dx < I32_ZERO ? -dx : dx, ady = dy < I32_ZERO ? -dy : dy;
            uint32_t col = r2 <= PLATFORM_ICON_BG_R2 ? PLATFORM_ICON_COL_BG : PLATFORM_ICON_COL_CLEAR;
            bool splat = ((x * PLATFORM_ICON_SPLAT_PRIME_X + y * PLATFORM_ICON_SPLAT_PRIME_Y) % PLATFORM_ICON_SPLAT_MOD == I32_ZERO) && r2 < PLATFORM_ICON_OUTER_R2;
            int d1 = x > PLATFORM_ICON_DRIP_X1 ? x - PLATFORM_ICON_DRIP_X1 : PLATFORM_ICON_DRIP_X1 - x;
            int d2 = x > PLATFORM_ICON_DRIP_X2 ? x - PLATFORM_ICON_DRIP_X2 : PLATFORM_ICON_DRIP_X2 - x;
            bool side_drip = (d1 <= PLATFORM_ICON_DRIP_HALF || d2 <= PLATFORM_ICON_DRIP_HALF) && y > PLATFORM_ICON_CENTER && y < PLATFORM_ICON_DRIP_LEN;
            bool mid_drip = adx <= PLATFORM_ICON_DRIP_HALF && y > PLATFORM_ICON_RETICLE_SPAN && y < PLATFORM_ICON_DRIP_CENTER_LEN;
            bool drip = side_drip || mid_drip;
            if (r2 <= PLATFORM_ICON_OUTER_R2 || splat || drip) { col = PLATFORM_ICON_COL_BLOOD_DARK; }
            if ((r2 >= PLATFORM_ICON_RING_MIN_R2 && r2 <= PLATFORM_ICON_RING_MAX_R2) || drip || splat) { col = PLATFORM_ICON_COL_BLOOD_BRIGHT; }
            if (r2 <= PLATFORM_ICON_CORE_R2 || ((adx <= PLATFORM_ICON_RETICLE_HALF || ady <= PLATFORM_ICON_RETICLE_HALF) && adx <= PLATFORM_ICON_RETICLE_SPAN && ady <= PLATFORM_ICON_RETICLE_SPAN && r2 >= PLATFORM_ICON_GAP_R2)) { col = PLATFORM_ICON_COL_CROSSHAIR; }
            pixels[y * PLATFORM_ICON_DIM + x] = col;
        }
    }
    SDL_Surface *surf = SDL_CreateSurfaceFrom(PLATFORM_ICON_DIM, PLATFORM_ICON_DIM, SDL_PIXELFORMAT_RGBA32, pixels, PLATFORM_ICON_PITCH);
    if (surf != NULL) {
        (void)SDL_SetWindowIcon(window, surf);
        SDL_DestroySurface(surf);
    }
}

static EngineResult sdl3_vtable_create_window(void *user_data, const PlatformWindowConfig *config, PlatformWindow *out_window)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    SDL_WindowFlags flags = (SDL_WindowFlags)U32_ZERO;
    const char *title = NULL;
    if (b == NULL || config == NULL || out_window == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!b->initialized && sdl3_vtable_init(user_data) != ENGINE_RESULT_OK) { return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE; }
    if (config->resizable) { flags |= SDL_WINDOW_RESIZABLE; }
    if (config->high_dpi) { flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY; }
    if (config->fullscreen) { flags |= SDL_WINDOW_FULLSCREEN; }
    if (config->hidden) { flags |= SDL_WINDOW_HIDDEN; }
    if (!config->focusable) { flags |= SDL_WINDOW_NOT_FOCUSABLE; }
    title = (config->title_utf8[INDEX_FIRST] != CHAR_NULL_TERMINATOR) ? config->title_utf8 : PLATFORM_WINDOW_DEFAULT_TITLE;
    b->sdl_window = SDL_CreateWindow(title, (int)config->width, (int)config->height, flags);
    if (b->sdl_window == NULL) { return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE; }
    sdl3_apply_window_icon(b->sdl_window);
    EngineResult present_status = sdl_gpu_framebuffer_create(b->allocator, b->sdl_window, config->vsync, &b->presenter);
    if (present_status != ENGINE_RESULT_OK) {
        SDL_DestroyWindow(b->sdl_window);
        b->sdl_window = NULL;
        return present_status;
    }
    SDL_SetWindowMinimumSize(b->sdl_window, (int)config->min_width, (int)config->min_height);
    (void)SDL_ShowCursor();
    out_window->native_handle = (void *)b->sdl_window;
    out_window->render_device = sdl_gpu_framebuffer_device(b->presenter);
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_vtable_destroy_window(void *user_data, PlatformWindow *window)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    (void)window;
    if (b == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (b->presenter != NULL) {
        engine_result_ignore(sdl_gpu_framebuffer_destroy(b->presenter));
        b->presenter = NULL;
    }
    if (b->sdl_window != NULL) { SDL_DestroyWindow(b->sdl_window); b->sdl_window = NULL; }
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_vtable_poll_events(void *user_data, PlatformEvent *out_events, size_t max_events, size_t *out_count)
{
    SDL_Event sdl_ev = {0};
    size_t count = SIZE_ZERO;
    (void)user_data;
    if (out_events == NULL || out_count == NULL || max_events == SIZE_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    while (count < max_events && SDL_PollEvent(&sdl_ev)) {
        if (sdl3_event_translate(&sdl_ev, &out_events[count])) { count += SIZE_ONE; }
    }
    *out_count = count;
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_vtable_get_window_size(void *user_data, const PlatformWindow *window, uint32_t *out_width, uint32_t *out_height)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    int w = I32_ZERO, h = I32_ZERO;
    (void)window;
    if (b == NULL || b->sdl_window == NULL || out_width == NULL || out_height == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!SDL_GetWindowSize(b->sdl_window, &w, &h)) { return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE; }
    *out_width = (uint32_t)w;
    *out_height = (uint32_t)h;
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_vtable_get_drawable_size(void *user_data, const PlatformWindow *window, uint32_t *out_width, uint32_t *out_height)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    int w = I32_ZERO, h = I32_ZERO;
    (void)window;
    if (b == NULL || b->sdl_window == NULL || out_width == NULL || out_height == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!SDL_GetWindowSizeInPixels(b->sdl_window, &w, &h)) { return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE; }
    *out_width = (uint32_t)w;
    *out_height = (uint32_t)h;
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_vtable_get_dpi_scale(void *user_data, const PlatformWindow *window, float *out_scale)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    float scale = FLOAT_ZERO;
    (void)window;
    if (b == NULL || b->sdl_window == NULL || out_scale == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    scale = SDL_GetDisplayContentScale(SDL_GetDisplayForWindow(b->sdl_window));
    *out_scale = (scale > FLOAT_ZERO) ? scale : PLATFORM_DEFAULT_DPI_SCALE;
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_vtable_set_window_title(void *user_data, PlatformWindow *window, StringView title_utf8)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    char title_buf[PLATFORM_MAX_TITLE_BYTES] = {0};
    (void)window;
    if (b == NULL || b->sdl_window == NULL || title_utf8.bytes == NULL || title_utf8.length_bytes >= sizeof(title_buf)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memcpy(title_buf, title_utf8.bytes, title_utf8.length_bytes);
    title_buf[title_utf8.length_bytes] = CHAR_NULL_TERMINATOR;
    return SDL_SetWindowTitle(b->sdl_window, title_buf) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
}

static void *sdl3_vtable_get_native_window_handle(void *user_data, const PlatformWindow *window)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    (void)window;
    return (b != NULL) ? (void *)b->sdl_window : NULL;
}

static void sdl3_vtable_delay_ms(void *user_data, uint32_t ms)
{
    (void)user_data;
    SDL_Delay((uint64_t)ms);
}

static uint64_t sdl3_vtable_get_counter(void *user_data)
{
    (void)user_data;
    return SDL_GetPerformanceCounter();
}

static uint64_t sdl3_vtable_get_frequency(void *user_data)
{
    (void)user_data;
    return SDL_GetPerformanceFrequency();
}

static EngineResult sdl3_vtable_present_framebuffer(void *user_data, PlatformWindow *window, const uint32_t *pixels, uint32_t width, uint32_t height)
{
    (void)window;
    Sdl3PlatformBackend *backend = (Sdl3PlatformBackend *)user_data;
    if (backend == NULL || backend->presenter == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return sdl_gpu_framebuffer_present(backend->presenter, pixels, width, height);
}

static EngineResult sdl3_set_relative_mouse(void *user_data, bool enabled)
{
    Sdl3PlatformBackend *backend = (Sdl3PlatformBackend *)user_data;
    if (backend == NULL || backend->sdl_window == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    return SDL_SetWindowRelativeMouseMode(backend->sdl_window, enabled) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
}

static EngineResult sdl3_set_display_settings(void *user_data, PlatformWindow *window, const PlatformDisplaySettings *settings)
{
    Sdl3PlatformBackend *b = (Sdl3PlatformBackend *)user_data;
    if (b == NULL || settings == NULL || settings->width == U32_ZERO || settings->height == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (b->sdl_window != NULL) {
        SDL_SetWindowSize(b->sdl_window, (int)settings->width, (int)settings->height);
        bool fullscreen = (settings->mode != PLATFORM_DISPLAY_WINDOWED);
        SDL_SetWindowFullscreen(b->sdl_window, fullscreen);
    }
    if (window != NULL) {
        window->current_width = settings->width;
        window->current_height = settings->height;
        window->config.width = settings->width;
        window->config.height = settings->height;
        window->config.fullscreen = (settings->mode != PLATFORM_DISPLAY_WINDOWED);
        window->config.vsync = settings->vsync;
    }
    return ENGINE_RESULT_OK;
}

PlatformBackendVTable sdl3_platform_backend_vtable(void)
{
    PlatformBackendVTable vt = {0};
    vt.init = sdl3_vtable_init;
    vt.shutdown = sdl3_vtable_shutdown;
    vt.create_window = sdl3_vtable_create_window;
    vt.destroy_window = sdl3_vtable_destroy_window;
    vt.poll_events = sdl3_vtable_poll_events;
    vt.get_window_size = sdl3_vtable_get_window_size;
    vt.get_drawable_size = sdl3_vtable_get_drawable_size;
    vt.get_dpi_scale = sdl3_vtable_get_dpi_scale;
    vt.set_window_title = sdl3_vtable_set_window_title;
    vt.get_native_window_handle = sdl3_vtable_get_native_window_handle;
    vt.delay_ms = sdl3_vtable_delay_ms;
    vt.get_counter = sdl3_vtable_get_counter;
    vt.get_frequency = sdl3_vtable_get_frequency;
    vt.present_framebuffer = sdl3_vtable_present_framebuffer;
    vt.set_relative_mouse = sdl3_set_relative_mouse;
    vt.set_display_settings = sdl3_set_display_settings;
    return vt;
}

EngineResult sdl3_platform_backend_create(Allocator *allocator, Sdl3PlatformBackend **out_backend)
{
    Sdl3PlatformBackend *backend = NULL;
    if (allocator == NULL || out_backend == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(Sdl3PlatformBackend), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&backend);
    if (status != ENGINE_RESULT_OK) { return status; }
    backend->allocator = allocator;
    *out_backend = backend;
    return ENGINE_RESULT_OK;
}

EngineResult sdl3_platform_backend_destroy(Sdl3PlatformBackend *backend)
{
    Allocator *allocator = NULL;
    if (backend == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    allocator = backend->allocator;
    if (backend->presenter != NULL) {
        engine_result_ignore(sdl_gpu_framebuffer_destroy(backend->presenter));
    }
    if (backend->sdl_window != NULL) { SDL_DestroyWindow(backend->sdl_window); backend->sdl_window = NULL; }
    if (backend->initialized) { SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD); backend->initialized = false; }
    return allocator_free(allocator, backend, sizeof(Sdl3PlatformBackend));
}
