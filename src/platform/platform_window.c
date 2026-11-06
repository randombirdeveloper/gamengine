#include "platform/platform_window.h"
#include <string.h>
#include "core/core_defs.h"
#include "platform/platform_defs.h"

PlatformWindowConfig platform_window_config_default(void)
{
    PlatformWindowConfig cfg = {0};
    cfg.width = PLATFORM_WINDOW_DEFAULT_WIDTH;
    cfg.height = PLATFORM_WINDOW_DEFAULT_HEIGHT;
    cfg.min_width = PLATFORM_WINDOW_MIN_WIDTH;
    cfg.min_height = PLATFORM_WINDOW_MIN_HEIGHT;
    cfg.fullscreen = false;
    cfg.resizable = true;
    cfg.vsync = true;
    cfg.high_dpi = true;
    cfg.focusable = true;
    return cfg;
}

EngineResult platform_window_set_relative_mouse(PlatformWindow *window, bool enabled)
{
    if (window == NULL || !window->is_open || window->vtable.set_relative_mouse == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (window->relative_mouse == enabled) { return ENGINE_RESULT_OK; }
    EngineResult status = window->vtable.set_relative_mouse(window->backend_user_data, enabled);
    if (status == ENGINE_RESULT_OK) { window->relative_mouse = enabled; }
    return status;
}

EngineResult platform_window_create(
    const PlatformBackendVTable *vtable,
    void *backend_user_data,
    const PlatformWindowConfig *config,
    PlatformWindow *out_window)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (vtable == NULL || config == NULL || out_window == NULL ||
        vtable->create_window == NULL || vtable->destroy_window == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (config->width < config->min_width || config->height < config->min_height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_window = (PlatformWindow)CORE_ZERO_INIT;
    out_window->vtable = *vtable;
    out_window->backend_user_data = backend_user_data;
    out_window->config = *config;
    out_window->current_width = config->width;
    out_window->current_height = config->height;
    out_window->current_dpi_scale = PLATFORM_DEFAULT_DPI_SCALE;
    out_window->is_open = false;
    out_window->has_focus = false;

    status = vtable->create_window(backend_user_data, config, out_window);
    if (status == ENGINE_RESULT_OK) {
        out_window->is_open = true;
        out_window->has_focus = true;
    }
    return status;
}

EngineResult platform_window_destroy(PlatformWindow *window)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (window == NULL || window->vtable.destroy_window == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (window->is_open) {
        status = window->vtable.destroy_window(window->backend_user_data, window);
        window->is_open = false;
        window->has_focus = false;
        window->native_handle = NULL;
    }
    return status;
}

EngineResult platform_window_poll_events(
    PlatformWindow *window,
    PlatformEvent *out_events,
    size_t max_events,
    size_t *out_count)
{
    if (window == NULL || window->vtable.poll_events == NULL ||
        out_events == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return window->vtable.poll_events(window->backend_user_data, out_events, max_events, out_count);
}

EngineResult platform_window_get_size(
    const PlatformWindow *window,
    uint32_t *out_width,
    uint32_t *out_height)
{
    if (window == NULL || out_width == NULL || out_height == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (window->vtable.get_window_size != NULL) {
        return window->vtable.get_window_size(window->backend_user_data, window, out_width, out_height);
    }
    *out_width = window->current_width;
    *out_height = window->current_height;
    return ENGINE_RESULT_OK;
}

EngineResult platform_window_get_drawable_size(
    const PlatformWindow *window,
    uint32_t *out_width,
    uint32_t *out_height)
{
    if (window == NULL || out_width == NULL || out_height == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (window->vtable.get_drawable_size != NULL) {
        return window->vtable.get_drawable_size(window->backend_user_data, window, out_width, out_height);
    }
    *out_width = (uint32_t)((float)window->current_width * window->current_dpi_scale);
    *out_height = (uint32_t)((float)window->current_height * window->current_dpi_scale);
    return ENGINE_RESULT_OK;
}

EngineResult platform_window_get_dpi_scale(
    const PlatformWindow *window,
    float *out_scale)
{
    if (window == NULL || out_scale == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (window->vtable.get_dpi_scale != NULL) {
        return window->vtable.get_dpi_scale(window->backend_user_data, window, out_scale);
    }
    *out_scale = window->current_dpi_scale;
    return ENGINE_RESULT_OK;
}

EngineResult platform_window_set_title(
    PlatformWindow *window,
    StringView title_utf8)
{
    if (window == NULL || title_utf8.bytes == NULL ||
        title_utf8.length_bytes >= PLATFORM_MAX_TITLE_BYTES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (window->vtable.set_window_title != NULL) {
        return window->vtable.set_window_title(window->backend_user_data, window, title_utf8);
    }
    memcpy(window->config.title_utf8, title_utf8.bytes, title_utf8.length_bytes);
    window->config.title_utf8[title_utf8.length_bytes] = CHAR_NULL_TERMINATOR;
    return ENGINE_RESULT_OK;
}

void *platform_window_native_handle(const PlatformWindow *window)
{
    if (window == NULL) {
        return NULL;
    }
    if (window->vtable.get_native_window_handle != NULL) {
        return window->vtable.get_native_window_handle(window->backend_user_data, window);
    }
    return window->native_handle;
}

bool platform_window_is_open(const PlatformWindow *window)
{
    return (window != NULL) ? window->is_open : false;
}

bool platform_window_has_focus(const PlatformWindow *window)
{
    return (window != NULL) ? window->has_focus : false;
}

void platform_window_delay_ms(const PlatformWindow *window, uint32_t ms)
{
    if (window != NULL && window->vtable.delay_ms != NULL) {
        window->vtable.delay_ms(window->backend_user_data, ms);
    }
}

uint64_t platform_window_get_counter(const PlatformWindow *window)
{
    if (window != NULL && window->vtable.get_counter != NULL) {
        return window->vtable.get_counter(window->backend_user_data);
    }
    return PLATFORM_COUNTER_ZERO;
}

uint64_t platform_window_get_frequency(const PlatformWindow *window)
{
    if (window != NULL && window->vtable.get_frequency != NULL) {
        return window->vtable.get_frequency(window->backend_user_data);
    }
    return PLATFORM_FREQUENCY_DEFAULT;
}

EngineResult platform_window_present_framebuffer(
    PlatformWindow *window,
    const uint32_t *pixels,
    uint32_t width,
    uint32_t height)
{
    if (window == NULL || window->vtable.present_framebuffer == NULL || pixels == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return window->vtable.present_framebuffer(window->backend_user_data, window, pixels, width, height);
}

EngineResult platform_window_set_display_settings(
    PlatformWindow *window,
    const PlatformDisplaySettings *settings)
{
    if (window == NULL || settings == NULL || settings->width == U32_ZERO || settings->height == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (window->vtable.set_display_settings != NULL) {
        return window->vtable.set_display_settings(window->backend_user_data, window, settings);
    }
    window->current_width = settings->width;
    window->current_height = settings->height;
    window->config.width = settings->width;
    window->config.height = settings->height;
    window->config.fullscreen = (settings->mode != PLATFORM_DISPLAY_WINDOWED);
    window->config.vsync = settings->vsync;
    return ENGINE_RESULT_OK;
}
