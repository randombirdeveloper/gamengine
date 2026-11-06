#include "platform/backend_mock/mock_platform_backend.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "platform/platform_defs.h"

struct MockPlatformBackend {
    Allocator *allocator;
    PlatformEvent event_queue[PLATFORM_EVENT_QUEUE_CAPACITY];
    size_t event_head;
    size_t event_tail;
    size_t event_count;
    uint32_t width;
    uint32_t height;
    float dpi_scale;
    char title[PLATFORM_MAX_TITLE_BYTES];
    uint64_t counter;
    uint64_t frequency;
    uint32_t last_delay_ms;
    bool initialized;
    bool window_created;
};

static EngineResult mock_init(void *user_data)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    if (b == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    b->initialized = true;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_shutdown(void *user_data)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    if (b == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    b->initialized = false;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_create_window(void *user_data, const PlatformWindowConfig *config, PlatformWindow *out_window)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    if (b == NULL || config == NULL || out_window == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    b->window_created = true;
    b->width = config->width;
    b->height = config->height;
    if (b->dpi_scale <= FLOAT_ZERO) { b->dpi_scale = PLATFORM_DEFAULT_DPI_SCALE; }
    memcpy(b->title, config->title_utf8, sizeof(b->title));
    out_window->native_handle = (void *)b;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_destroy_window(void *user_data, PlatformWindow *window)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    (void)window;
    if (b == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    b->window_created = false;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_poll_events(void *user_data, PlatformEvent *out_events, size_t max_events, size_t *out_count)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    size_t popped = SIZE_ZERO;
    if (b == NULL || out_events == NULL || out_count == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    while (popped < max_events && b->event_count > SIZE_ZERO) {
        out_events[popped] = b->event_queue[b->event_head];
        b->event_head = (b->event_head + SIZE_ONE) % PLATFORM_EVENT_QUEUE_CAPACITY;
        b->event_count -= SIZE_ONE;
        popped += SIZE_ONE;
    }
    *out_count = popped;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_get_window_size(void *user_data, const PlatformWindow *window, uint32_t *out_width, uint32_t *out_height)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    (void)window;
    if (b == NULL || out_width == NULL || out_height == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_width = b->width;
    *out_height = b->height;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_get_drawable_size(void *user_data, const PlatformWindow *window, uint32_t *out_width, uint32_t *out_height)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    (void)window;
    if (b == NULL || out_width == NULL || out_height == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_width = (uint32_t)((float)b->width * b->dpi_scale);
    *out_height = (uint32_t)((float)b->height * b->dpi_scale);
    return ENGINE_RESULT_OK;
}

static EngineResult mock_get_dpi_scale(void *user_data, const PlatformWindow *window, float *out_scale)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    (void)window;
    if (b == NULL || out_scale == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_scale = b->dpi_scale;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_set_window_title(void *user_data, PlatformWindow *window, StringView title_utf8)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    (void)window;
    if (b == NULL || title_utf8.bytes == NULL || title_utf8.length_bytes >= sizeof(b->title)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memcpy(b->title, title_utf8.bytes, title_utf8.length_bytes);
    b->title[title_utf8.length_bytes] = CHAR_NULL_TERMINATOR;
    return ENGINE_RESULT_OK;
}

static void *mock_get_native_handle(void *user_data, const PlatformWindow *window)
{
    (void)window;
    return user_data;
}

static void mock_delay_ms(void *user_data, uint32_t ms)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    if (b != NULL) { b->last_delay_ms = ms; }
}

static uint64_t mock_get_counter(void *user_data)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    return (b != NULL) ? b->counter : PLATFORM_COUNTER_ZERO;
}

static uint64_t mock_get_frequency(void *user_data)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    return (b != NULL && b->frequency > PLATFORM_COUNTER_ZERO) ? b->frequency : PLATFORM_FREQUENCY_MOCK;
}

static EngineResult mock_present_framebuffer(void *user_data, PlatformWindow *window, const uint32_t *pixels, uint32_t width, uint32_t height)
{
    (void)user_data;
    (void)window;
    if (pixels == NULL || width == U32_ZERO || height == U32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    return ENGINE_RESULT_OK;
}

static EngineResult mock_set_relative_mouse(void *user_data, bool enabled)
{
    (void)enabled;
    MockPlatformBackend *backend = (MockPlatformBackend *)user_data;
    return backend != NULL && backend->window_created ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult mock_set_display_settings(void *user_data, PlatformWindow *window, const PlatformDisplaySettings *settings)
{
    MockPlatformBackend *b = (MockPlatformBackend *)user_data;
    if (b == NULL || settings == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    b->width = settings->width;
    b->height = settings->height;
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

PlatformBackendVTable mock_platform_backend_vtable(void)
{
    PlatformBackendVTable vt = {0};
    vt.init = mock_init;
    vt.shutdown = mock_shutdown;
    vt.create_window = mock_create_window;
    vt.destroy_window = mock_destroy_window;
    vt.poll_events = mock_poll_events;
    vt.get_window_size = mock_get_window_size;
    vt.get_drawable_size = mock_get_drawable_size;
    vt.get_dpi_scale = mock_get_dpi_scale;
    vt.set_window_title = mock_set_window_title;
    vt.get_native_window_handle = mock_get_native_handle;
    vt.delay_ms = mock_delay_ms;
    vt.get_counter = mock_get_counter;
    vt.get_frequency = mock_get_frequency;
    vt.present_framebuffer = mock_present_framebuffer;
    vt.set_relative_mouse = mock_set_relative_mouse;
    vt.set_display_settings = mock_set_display_settings;
    return vt;
}

EngineResult mock_platform_backend_create(Allocator *allocator, MockPlatformBackend **out_backend)
{
    MockPlatformBackend *backend = NULL;
    if (allocator == NULL || out_backend == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(MockPlatformBackend), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&backend);
    if (status != ENGINE_RESULT_OK) { return status; }
    backend->allocator = allocator;
    backend->dpi_scale = PLATFORM_DEFAULT_DPI_SCALE;
    backend->frequency = PLATFORM_FREQUENCY_MOCK;
    *out_backend = backend;
    return ENGINE_RESULT_OK;
}

EngineResult mock_platform_backend_destroy(MockPlatformBackend *backend)
{
    if (backend == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    return allocator_free(backend->allocator, backend, sizeof(MockPlatformBackend));
}

EngineResult mock_platform_backend_push_event(MockPlatformBackend *backend, const PlatformEvent *event)
{
    if (backend == NULL || event == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (backend->event_count >= PLATFORM_EVENT_QUEUE_CAPACITY) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    backend->event_queue[backend->event_tail] = *event;
    backend->event_tail = (backend->event_tail + SIZE_ONE) % PLATFORM_EVENT_QUEUE_CAPACITY;
    backend->event_count += SIZE_ONE;
    return ENGINE_RESULT_OK;
}

void mock_platform_backend_set_dpi(MockPlatformBackend *backend, float dpi_scale)
{
    if (backend != NULL && dpi_scale > FLOAT_ZERO) { backend->dpi_scale = dpi_scale; }
}

void mock_platform_backend_set_window_size(MockPlatformBackend *backend, uint32_t width, uint32_t height)
{
    if (backend != NULL) { backend->width = width; backend->height = height; }
}

bool mock_platform_backend_is_window_created(const MockPlatformBackend *backend)
{
    return (backend != NULL) ? backend->window_created : false;
}

const char *mock_platform_backend_window_title(const MockPlatformBackend *backend)
{
    return (backend != NULL) ? backend->title : PLATFORM_EMPTY_STRING;
}

void mock_platform_backend_set_counter(MockPlatformBackend *backend, uint64_t counter)
{
    if (backend != NULL) { backend->counter = counter; }
}

void mock_platform_backend_advance_counter(MockPlatformBackend *backend, uint64_t delta_ticks)
{
    if (backend != NULL) { backend->counter += delta_ticks; }
}

void mock_platform_backend_set_frequency(MockPlatformBackend *backend, uint64_t frequency)
{
    if (backend != NULL) { backend->frequency = frequency; }
}

uint32_t mock_platform_backend_last_delay_ms(const MockPlatformBackend *backend)
{
    return (backend != NULL) ? backend->last_delay_ms : U32_ZERO;
}
