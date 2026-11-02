#include "platform/backend_mock/test_mock_platform_backend.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "platform/backend_mock/mock_platform_backend.h"
#include "platform/backend_mock/test_mock_platform_backend_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"
#include "platform/platform_window.h"

static EngineResult mock_plat_oom_op(Allocator *allocator, void *user_data)
{
    MockPlatformBackend *mock = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = mock_platform_backend_create(allocator, &mock);
    if (status == ENGINE_RESULT_OK) {
        status = mock_platform_backend_destroy(mock);
    }
    return status;
}

static void test_queue_events_and_window_lifecycle(TestCaseContext *ctx)
{
    MockPlatformBackend *mock = NULL;
    PlatformBackendVTable vtable = {0};
    PlatformWindowConfig cfg = platform_window_config_default();
    PlatformWindow window = {0};
    PlatformEvent ev_in = {0};
    PlatformEvent ev_out = {0};

    size_t count = SIZE_ZERO;

    TEST_CHECK_OK(ctx, mock_platform_backend_create(ctx->allocator, &mock));
    vtable = mock_platform_backend_vtable();
    TEST_CHECK_TRUE(ctx, vtable.init != NULL);
    TEST_CHECK_TRUE(ctx, vtable.create_window != NULL);
    TEST_CHECK_TRUE(ctx, vtable.present_framebuffer != NULL);
    uint32_t dummy_px = U32_ZERO;
    TEST_CHECK_OK(ctx, vtable.present_framebuffer(mock, &window, &dummy_px, 1, 1));
    TEST_CHECK_RESULT(ctx, vtable.present_framebuffer(mock, &window, NULL, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    mock_platform_backend_set_counter(mock, 100ULL);
    TEST_CHECK_U64_EQ(ctx, vtable.get_counter(mock), 100ULL);
    mock_platform_backend_advance_counter(mock, 50ULL);
    TEST_CHECK_U64_EQ(ctx, vtable.get_counter(mock), 150ULL);
    vtable.delay_ms(mock, 16U);
    TEST_CHECK_U32_EQ(ctx, mock_platform_backend_last_delay_ms(mock), 16U);

    TEST_CHECK_FALSE(ctx, mock_platform_backend_is_window_created(mock));
    TEST_CHECK_OK(ctx, vtable.create_window(mock, &cfg, &window));
    window.is_open = true;
    window.vtable = vtable;
    window.backend_user_data = mock;
    TEST_CHECK_OK(ctx, platform_window_set_relative_mouse(&window, true));
    TEST_CHECK_TRUE(ctx, window.relative_mouse);
    TEST_CHECK_OK(ctx, platform_window_set_relative_mouse(&window, false));
    TEST_CHECK_FALSE(ctx, window.relative_mouse);
    TEST_CHECK_TRUE(ctx, mock_platform_backend_is_window_created(mock));

    ev_in.type = PLATFORM_EVENT_KEY_DOWN;
    ev_in.data.key.scancode = PLATFORM_SCANCODE_SPACE;
    TEST_CHECK_OK(ctx, mock_platform_backend_push_event(mock, &ev_in));

    TEST_CHECK_OK(ctx, vtable.poll_events(mock, &ev_out, SIZE_ONE, &count));
    TEST_CHECK_SIZE_EQ(ctx, count, SIZE_ONE);
    TEST_CHECK_U32_EQ(ctx, ev_out.type, PLATFORM_EVENT_KEY_DOWN);
    TEST_CHECK_U32_EQ(ctx, ev_out.data.key.scancode, PLATFORM_SCANCODE_SPACE);

    TEST_CHECK_OK(ctx, vtable.poll_events(mock, &ev_out, SIZE_ONE, &count));
    TEST_CHECK_SIZE_EQ(ctx, count, SIZE_ZERO);

    TEST_CHECK_OK(ctx, vtable.destroy_window(mock, &window));
    TEST_CHECK_FALSE(ctx, mock_platform_backend_is_window_created(mock));
    TEST_CHECK_OK(ctx, mock_platform_backend_destroy(mock));
}

static void test_mock_platform_dpi_and_size_overrides(TestCaseContext *ctx)
{
    MockPlatformBackend *mock = NULL;
    PlatformBackendVTable vtable = {0};
    PlatformWindow window = {0};
    float dpi = FLOAT_ZERO;
    uint32_t w = U32_ZERO;
    uint32_t h = U32_ZERO;

    TEST_CHECK_OK(ctx, mock_platform_backend_create(ctx->allocator, &mock));
    vtable = mock_platform_backend_vtable();

    mock_platform_backend_set_dpi(mock, TEST_MOCK_PLAT_CUSTOM_DPI);
    TEST_CHECK_OK(ctx, vtable.get_dpi_scale(mock, &window, &dpi));
    TEST_CHECK_FLOAT_NEAR(ctx, dpi, TEST_MOCK_PLAT_CUSTOM_DPI, TEST_MOCK_PLAT_FLOAT_EPS);

    mock_platform_backend_set_dpi(mock, TEST_MOCK_PLAT_INVALID_DPI);
    TEST_CHECK_OK(ctx, vtable.get_dpi_scale(mock, &window, &dpi));
    TEST_CHECK_FLOAT_NEAR(ctx, dpi, TEST_MOCK_PLAT_CUSTOM_DPI, TEST_MOCK_PLAT_FLOAT_EPS);

    mock_platform_backend_set_window_size(mock, TEST_MOCK_PLAT_CUSTOM_WIDTH, TEST_MOCK_PLAT_CUSTOM_HEIGHT);
    TEST_CHECK_OK(ctx, vtable.get_window_size(mock, &window, &w, &h));
    TEST_CHECK_U32_EQ(ctx, w, TEST_MOCK_PLAT_CUSTOM_WIDTH);
    TEST_CHECK_U32_EQ(ctx, h, TEST_MOCK_PLAT_CUSTOM_HEIGHT);

    TEST_CHECK_OK(ctx, mock_platform_backend_destroy(mock));
}

static void test_mock_platform_invalid_args_and_oom(TestCaseContext *ctx)
{
    MockPlatformBackend *mock = NULL;
    TEST_CHECK_TRUE(
        ctx, mock_platform_backend_create(NULL, &mock) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx, mock_platform_backend_create(ctx->allocator, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx, mock_platform_backend_destroy(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    fixture_memory_run_oom_sweep(ctx, mock_plat_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_mock_platform_cases[] = {
    {TEST_CASE_MOCK_PLAT_LIFECYCLE, test_queue_events_and_window_lifecycle},
    {TEST_CASE_MOCK_PLAT_DPI, test_mock_platform_dpi_and_size_overrides},
    {TEST_CASE_MOCK_PLAT_BOUNDS, test_mock_platform_invalid_args_and_oom}};

void test_mock_platform_backend_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MOCK_PLATFORM_SUITE_NAME;
    suite.cases = k_mock_platform_cases;
    suite.case_count = sizeof(k_mock_platform_cases) / sizeof(k_mock_platform_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
