#include "platform/test_platform_window.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"
#include "platform/platform_window.h"
#include "platform/test_platform_window_defs.h"

typedef struct DummyPlatformBackend {
    bool created;
    bool destroyed;
    uint32_t width;
    uint32_t height;
    float dpi;
    char title[PLATFORM_MAX_TITLE_BYTES];
} DummyPlatformBackend;

static EngineResult dummy_create_window(
    void *user_data,
    const PlatformWindowConfig *config,
    PlatformWindow *out_window)
{
    DummyPlatformBackend *b = (DummyPlatformBackend *)user_data;
    if (b == NULL || config == NULL || out_window == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->created = true;
    b->width = config->width;
    b->height = config->height;
    b->dpi = TEST_PLATFORM_TEST_DPI_SCALE;
    out_window->native_handle = b;
    return ENGINE_RESULT_OK;
}

static EngineResult dummy_destroy_window(
    void *user_data,
    PlatformWindow *window)
{
    DummyPlatformBackend *b = (DummyPlatformBackend *)user_data;
    if (b == NULL || window == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->destroyed = true;
    return ENGINE_RESULT_OK;
}

static EngineResult dummy_poll_events(
    void *user_data,
    PlatformEvent *out_events,
    size_t max_events,
    size_t *out_count)
{
    (void)user_data;
    if (out_events == NULL || out_count == NULL || max_events == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_events[INDEX_FIRST].type = PLATFORM_EVENT_WINDOW_FOCUS_GAINED;
    out_events[INDEX_FIRST].timestamp_ticks = U64_ONE;
    *out_count = SIZE_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult dummy_set_title(
    void *user_data,
    PlatformWindow *window,
    StringView title_utf8)
{
    DummyPlatformBackend *b = (DummyPlatformBackend *)user_data;
    (void)window;
    if (b == NULL || title_utf8.bytes == NULL || title_utf8.length_bytes >= sizeof(b->title)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memcpy(b->title, title_utf8.bytes, title_utf8.length_bytes);
    b->title[title_utf8.length_bytes] = CHAR_NULL_TERMINATOR;
    return ENGINE_RESULT_OK;
}

static void dummy_delay(void *user_data, uint32_t ms)
{
    DummyPlatformBackend *b = (DummyPlatformBackend *)user_data;
    if (b != NULL) {
        b->width += ms;
    }
}

static void test_window_create_events_and_destroy(TestCaseContext *ctx)
{
    DummyPlatformBackend backend = {0};
    PlatformBackendVTable vtable = {0};
    PlatformWindowConfig cfg = platform_window_config_default();
    PlatformWindow window = {0};
    PlatformEvent events[PLATFORM_EVENT_QUEUE_CAPACITY] = {0};
    size_t count = SIZE_ZERO;
    uint32_t w = U32_ZERO;
    uint32_t h = U32_ZERO;

    vtable.create_window = dummy_create_window;
    vtable.destroy_window = dummy_destroy_window;
    vtable.poll_events = dummy_poll_events;
    vtable.set_window_title = dummy_set_title;
    vtable.delay_ms = dummy_delay;

    cfg.width = TEST_PLATFORM_CUSTOM_WIDTH;
    cfg.height = TEST_PLATFORM_CUSTOM_HEIGHT;

    TEST_CHECK_OK(ctx, platform_window_create(&vtable, &backend, &cfg, &window));
    TEST_CHECK_TRUE(ctx, platform_window_is_open(&window));
    TEST_CHECK_TRUE(ctx, platform_window_has_focus(&window));
    TEST_CHECK_NOT_NULL(ctx, platform_window_native_handle(&window));

    platform_window_delay_ms(&window, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, backend.width, TEST_PLATFORM_CUSTOM_WIDTH + U32_ONE);
    platform_window_delay_ms(NULL, U32_ONE);

    TEST_CHECK_OK(ctx, platform_window_get_size(&window, &w, &h));
    TEST_CHECK_U32_EQ(ctx, w, TEST_PLATFORM_CUSTOM_WIDTH);
    TEST_CHECK_U32_EQ(ctx, h, TEST_PLATFORM_CUSTOM_HEIGHT);

    TEST_CHECK_OK(ctx, platform_window_poll_events(&window, events, PLATFORM_EVENT_QUEUE_CAPACITY, &count));
    TEST_CHECK_SIZE_EQ(ctx, count, SIZE_ONE);
    TEST_CHECK_TRUE(ctx, events[INDEX_FIRST].type == PLATFORM_EVENT_WINDOW_FOCUS_GAINED);

    TEST_CHECK_OK(ctx, platform_window_set_title(&window, string_view_from_cstr(TEST_PLATFORM_TITLE_TEXT)));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_cstr(backend.title), string_view_from_cstr(TEST_PLATFORM_TITLE_TEXT));

    TEST_CHECK_OK(ctx, platform_window_destroy(&window));
    TEST_CHECK_FALSE(ctx, platform_window_is_open(&window));
    TEST_CHECK_TRUE(ctx, backend.destroyed);
    TEST_CHECK_RESULT(ctx, platform_window_present_framebuffer(NULL, NULL, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_events_scancode_lookup_and_categories(TestCaseContext *ctx)
{
    TEST_CHECK_TRUE(ctx, platform_event_is_window(PLATFORM_EVENT_WINDOW_CLOSE));
    TEST_CHECK_TRUE(ctx, platform_event_is_window(PLATFORM_EVENT_WINDOW_DPI_CHANGED));
    TEST_CHECK_FALSE(ctx, platform_event_is_window(PLATFORM_EVENT_KEY_DOWN));

    TEST_CHECK_TRUE(ctx, platform_event_is_key(PLATFORM_EVENT_KEY_DOWN));
    TEST_CHECK_TRUE(ctx, platform_event_is_key(PLATFORM_EVENT_KEY_UP));
    TEST_CHECK_TRUE(ctx, platform_event_is_key(PLATFORM_EVENT_TEXT_INPUT));
    TEST_CHECK_FALSE(ctx, platform_event_is_key(PLATFORM_EVENT_MOUSE_MOTION));

    TEST_CHECK_TRUE(ctx, platform_event_is_mouse(PLATFORM_EVENT_MOUSE_MOTION));
    TEST_CHECK_TRUE(ctx, platform_event_is_mouse(PLATFORM_EVENT_MOUSE_BUTTON_DOWN));
    TEST_CHECK_TRUE(ctx, platform_event_is_mouse(PLATFORM_EVENT_MOUSE_WHEEL));
    TEST_CHECK_FALSE(ctx, platform_event_is_mouse(PLATFORM_EVENT_GAMEPAD_BUTTON_DOWN));

    TEST_CHECK_TRUE(ctx, platform_event_is_gamepad(PLATFORM_EVENT_GAMEPAD_ADDED));
    TEST_CHECK_TRUE(ctx, platform_event_is_gamepad(PLATFORM_EVENT_GAMEPAD_AXIS_MOTION));

    TEST_CHECK_STR_VIEW_EQ(
        ctx,
        string_view_from_cstr(platform_scancode_name(PLATFORM_SCANCODE_SPACE)),
        string_view_from_cstr(TEST_PLATFORM_SCANCODE_SPACE_STR));

    TEST_CHECK_TRUE(
        ctx,
        platform_scancode_from_name(string_view_from_cstr(TEST_PLATFORM_SCANCODE_W_STR)) ==
            PLATFORM_SCANCODE_W);
    TEST_CHECK_TRUE(
        ctx,
        platform_scancode_from_name(string_view_from_cstr(TEST_PLATFORM_SCANCODE_ESCAPE_STR)) ==
            PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_TRUE(
        ctx,
        platform_scancode_from_name(string_view_empty()) == PLATFORM_SCANCODE_UNKNOWN);
}

static void test_display_settings(TestCaseContext *ctx)
{
    PlatformWindow window = {0};
    PlatformDisplaySettings settings = {
        .width = TEST_PLATFORM_CUSTOM_WIDTH,
        .height = TEST_PLATFORM_CUSTOM_HEIGHT,
        .mode = PLATFORM_DISPLAY_BORDERLESS,
        .vsync = true
    };
    TEST_CHECK_RESULT(ctx, platform_window_set_display_settings(NULL, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, platform_window_set_display_settings(&window, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    PlatformDisplaySettings zero_settings = {0};
    TEST_CHECK_RESULT(ctx, platform_window_set_display_settings(&window, &zero_settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, platform_window_set_display_settings(&window, &settings));
    TEST_CHECK_U32_EQ(ctx, window.current_width, TEST_PLATFORM_CUSTOM_WIDTH);
    TEST_CHECK_U32_EQ(ctx, window.current_height, TEST_PLATFORM_CUSTOM_HEIGHT);
    TEST_CHECK_TRUE(ctx, window.config.fullscreen);
    TEST_CHECK_TRUE(ctx, window.config.vsync);
}

static const TestCaseDesc k_platform_window_cases[] = {
    {TEST_CASE_PLATFORM_WINDOW_LIFECYCLE, test_window_create_events_and_destroy},
    {TEST_CASE_PLATFORM_WINDOW_EVENTS, test_events_scancode_lookup_and_categories},
    {TEST_CASE_PLATFORM_WINDOW_DISPLAY, test_display_settings}};

void test_platform_window_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PLATFORM_WINDOW_SUITE_NAME;
    suite.cases = k_platform_window_cases;
    suite.case_count = sizeof(k_platform_window_cases) / sizeof(k_platform_window_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
