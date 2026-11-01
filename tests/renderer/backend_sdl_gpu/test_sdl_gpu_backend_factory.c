#include "renderer/backend_sdl_gpu/test_sdl_gpu_backend_factory.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_backend_factory.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_backend_factory_defs.h"

static void test_sdl_gpu_backend_factory_headless(TestCaseContext *ctx)
{
    SdlGpuBackendFactoryConfig config = {
        .driver_name = NULL,
        .present_mode = NULL,
        .window_width = TEST_FACTORY_WIDTH,
        .window_height = TEST_FACTORY_HEIGHT,
        .debug_mode = false
    };

    RhiDevice rhi_dev = {0};
    void *backend_state = NULL;
    TEST_CHECK_OK(ctx, sdl_gpu_backend_factory_create(
        ctx->allocator, NULL, &config, &rhi_dev, &backend_state));
    TEST_CHECK_TRUE(ctx, rhi_dev.vtable != NULL);
    TEST_CHECK_TRUE(ctx, backend_state != NULL);

    RhiFrameInfo info = {0};
    TEST_CHECK_OK(ctx, rhi_device_begin_frame(&rhi_dev, &info));
    TEST_CHECK_TRUE(ctx, info.is_renderable);
    TEST_CHECK_OK(ctx, rhi_device_end_frame(&rhi_dev));

    TEST_CHECK_OK(ctx, sdl_gpu_backend_factory_destroy(ctx->allocator, backend_state));
}

static void test_sdl_gpu_backend_factory_guards(TestCaseContext *ctx)
{
    RhiDevice rhi_dev = {0};
    void *backend_state = NULL;

    TEST_CHECK_RESULT(ctx, sdl_gpu_backend_factory_create(
        NULL, NULL, NULL, &rhi_dev, &backend_state), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_backend_factory_create(
        ctx->allocator, NULL, NULL, NULL, &backend_state), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_backend_factory_create(
        ctx->allocator, NULL, NULL, &rhi_dev, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, sdl_gpu_backend_factory_destroy(NULL, TEST_FACTORY_DUMMY_PTR), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_backend_factory_destroy(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc FACTORY_TEST_CASES[] = {
    { TEST_FACTORY_CASE_HEADLESS, test_sdl_gpu_backend_factory_headless },
    { TEST_FACTORY_CASE_GUARDS, test_sdl_gpu_backend_factory_guards }
};

void test_sdl_gpu_backend_factory_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FACTORY_SUITE_NAME;
    suite.cases = FACTORY_TEST_CASES;
    suite.case_count = sizeof(FACTORY_TEST_CASES) / sizeof(FACTORY_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
