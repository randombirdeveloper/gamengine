#ifndef PLATFORM_PLATFORM_WINDOW_H
#define PLATFORM_PLATFORM_WINDOW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"

typedef struct PlatformWindowConfig {
    uint32_t width;
    uint32_t height;
    uint32_t min_width;
    uint32_t min_height;
    bool fullscreen;
    bool resizable;
    bool vsync;
    bool high_dpi;
    char title_utf8[PLATFORM_MAX_TITLE_BYTES];
    bool hidden;
    bool focusable;
} PlatformWindowConfig;

typedef enum PlatformDisplayMode {
    PLATFORM_DISPLAY_WINDOWED,
    PLATFORM_DISPLAY_BORDERLESS,
    PLATFORM_DISPLAY_EXCLUSIVE
} PlatformDisplayMode;

typedef struct PlatformDisplaySettings {
    uint32_t width;
    uint32_t height;
    PlatformDisplayMode mode;
    bool vsync;
} PlatformDisplaySettings;

typedef struct PlatformWindow PlatformWindow;
typedef struct RhiDevice RhiDevice;

typedef struct PlatformBackendVTable {
    EngineResult (*init)(void *user_data);
    EngineResult (*shutdown)(void *user_data);
    EngineResult (*create_window)(
        void *user_data,
        const PlatformWindowConfig *config,
        PlatformWindow *out_window);
    EngineResult (*destroy_window)(
        void *user_data,
        PlatformWindow *window);
    EngineResult (*poll_events)(
        void *user_data,
        PlatformEvent *out_events,
        size_t max_events,
        size_t *out_count);
    EngineResult (*get_window_size)(
        void *user_data,
        const PlatformWindow *window,
        uint32_t *out_width,
        uint32_t *out_height);
    EngineResult (*get_drawable_size)(
        void *user_data,
        const PlatformWindow *window,
        uint32_t *out_width,
        uint32_t *out_height);
    EngineResult (*get_dpi_scale)(
        void *user_data,
        const PlatformWindow *window,
        float *out_scale);
    EngineResult (*set_window_title)(
        void *user_data,
        PlatformWindow *window,
        StringView title_utf8);
    void *(*get_native_window_handle)(
        void *user_data,
        const PlatformWindow *window);
    void (*delay_ms)(
        void *user_data,
        uint32_t ms);
    uint64_t (*get_counter)(
        void *user_data);
    uint64_t (*get_frequency)(
        void *user_data);
    EngineResult (*present_framebuffer)(
        void *user_data,
        PlatformWindow *window,
        const uint32_t *pixels,
        uint32_t width,
        uint32_t height);
    EngineResult (*set_relative_mouse)(void *user_data, bool enabled);
    EngineResult (*set_display_settings)(
        void *user_data,
        PlatformWindow *window,
        const PlatformDisplaySettings *settings);
} PlatformBackendVTable;

struct PlatformWindow {
    PlatformBackendVTable vtable;
    void *backend_user_data;
    void *native_handle;
    RhiDevice *render_device;
    PlatformWindowConfig config;
    uint32_t current_width;
    uint32_t current_height;
    float current_dpi_scale;
    bool is_open;
    bool has_focus;
    bool relative_mouse;
};

PlatformWindowConfig platform_window_config_default(void);

ENGINE_NODISCARD EngineResult platform_window_create(
    const PlatformBackendVTable *vtable,
    void *backend_user_data,
    const PlatformWindowConfig *config,
    PlatformWindow *out_window);

ENGINE_NODISCARD EngineResult platform_window_destroy(
    PlatformWindow *window);

ENGINE_NODISCARD EngineResult platform_window_poll_events(
    PlatformWindow *window,
    PlatformEvent *out_events,
    size_t max_events,
    size_t *out_count);

ENGINE_NODISCARD EngineResult platform_window_get_size(
    const PlatformWindow *window,
    uint32_t *out_width,
    uint32_t *out_height);

ENGINE_NODISCARD EngineResult platform_window_get_drawable_size(
    const PlatformWindow *window,
    uint32_t *out_width,
    uint32_t *out_height);

ENGINE_NODISCARD EngineResult platform_window_get_dpi_scale(
    const PlatformWindow *window,
    float *out_scale);

ENGINE_NODISCARD EngineResult platform_window_set_title(
    PlatformWindow *window,
    StringView title_utf8);

void *platform_window_native_handle(const PlatformWindow *window);

bool platform_window_is_open(const PlatformWindow *window);

bool platform_window_has_focus(const PlatformWindow *window);
ENGINE_NODISCARD EngineResult platform_window_set_relative_mouse(PlatformWindow *window, bool enabled);

void platform_window_delay_ms(const PlatformWindow *window, uint32_t ms);

uint64_t platform_window_get_counter(const PlatformWindow *window);

uint64_t platform_window_get_frequency(const PlatformWindow *window);

ENGINE_NODISCARD EngineResult platform_window_present_framebuffer(
    PlatformWindow *window,
    const uint32_t *pixels,
    uint32_t width,
    uint32_t height);

ENGINE_NODISCARD EngineResult platform_window_set_display_settings(
    PlatformWindow *window,
    const PlatformDisplaySettings *settings);

#endif
