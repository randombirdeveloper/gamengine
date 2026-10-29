#include "platform/backend_sdl3/test_sdl3_platform_backend.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "platform/backend_sdl3/sdl3_platform_backend.h"
#include "platform/backend_sdl3/test_sdl3_platform_backend_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_window.h"

static void test_sdl3_platform_create_destroy(TestCaseContext *ctx)
{
    Sdl3PlatformBackend *backend = NULL;
    PlatformBackendVTable vtable = {0};

    TEST_CHECK_OK(ctx, sdl3_platform_backend_create(ctx->allocator, &backend));
    TEST_CHECK_TRUE(ctx, backend != NULL);

    vtable = sdl3_platform_backend_vtable();
    TEST_CHECK_TRUE(ctx, vtable.init != NULL);
    TEST_CHECK_TRUE(ctx, vtable.create_window != NULL);
    TEST_CHECK_TRUE(ctx, vtable.poll_events != NULL);
    TEST_CHECK_TRUE(ctx, vtable.destroy_window != NULL);
    TEST_CHECK_TRUE(ctx, vtable.get_window_size != NULL);
    TEST_CHECK_TRUE(ctx, vtable.get_dpi_scale != NULL);
    TEST_CHECK_TRUE(ctx, vtable.set_window_title != NULL);
    TEST_CHECK_TRUE(ctx, vtable.present_framebuffer != NULL);

    TEST_CHECK_OK(ctx, sdl3_platform_backend_destroy(backend));
}

static void test_sdl3_platform_invalid_args(TestCaseContext *ctx)
{
    Sdl3PlatformBackend *backend = NULL;
    PlatformBackendVTable vtable = sdl3_platform_backend_vtable();

    TEST_CHECK_TRUE(
        ctx,
        vtable.present_framebuffer(NULL, NULL, NULL, 0, 0) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        sdl3_platform_backend_create(NULL, &backend) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        sdl3_platform_backend_create(ctx->allocator, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        sdl3_platform_backend_destroy(NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_TRUE(
        ctx,
        vtable.create_window(NULL, NULL, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(
        ctx,
        vtable.destroy_window(NULL, NULL) == ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_sdl3_platform_cases[] = {
    {TEST_CASE_SDL3_PLAT_LIFECYCLE, test_sdl3_platform_create_destroy},
    {TEST_CASE_SDL3_PLAT_BOUNDS, test_sdl3_platform_invalid_args}};

void test_sdl3_platform_backend_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL3_PLAT_SUITE_NAME;
    suite.cases = k_sdl3_platform_cases;
    suite.case_count = sizeof(k_sdl3_platform_cases) / sizeof(k_sdl3_platform_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
