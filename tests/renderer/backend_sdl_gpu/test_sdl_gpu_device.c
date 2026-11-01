#include "renderer/backend_sdl_gpu/test_sdl_gpu_device.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_device.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_device_defs.h"

static void test_sdl_gpu_device_lifecycle_and_dispatch(TestCaseContext *ctx)
{
    SdlGpuDevice gpu_dev;
    SdlGpuDeviceConfig config = {
        .driver_name = NULL,
        .present_mode = SDL_GPU_SWAPCHAIN_MODE_VSYNC,
        .window_width = TEST_DEV_WIDTH,
        .window_height = TEST_DEV_HEIGHT,
        .debug_mode = false
    };

    TEST_CHECK_OK(ctx, sdl_gpu_device_init(&gpu_dev, ctx->allocator, NULL, &config));
    TEST_CHECK_TRUE(ctx, gpu_dev.is_initialized);

    RhiDevice rhi_dev;
    sdl_gpu_device_get_rhi_device(&gpu_dev, &rhi_dev);

    RhiFrameInfo info = {0};
    TEST_CHECK_OK(ctx, rhi_device_begin_frame(&rhi_dev, &info));
    TEST_CHECK_TRUE(ctx, info.is_renderable);
    TEST_CHECK_OK(ctx, rhi_device_get_frame_info(&rhi_dev, &info));
    TEST_CHECK_OK(ctx, rhi_device_end_frame(&rhi_dev));

    RhiBufferDesc b_desc = {
        .size_bytes = TEST_DEV_BUF_BYTES,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    RhiBufferHandle bh = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&rhi_dev, &b_desc, &bh));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(bh));

    uint32_t formats = SDL_GPU_COUNT_ZERO;
    TEST_CHECK_OK(ctx, rhi_device_get_supported_shader_formats(&rhi_dev, &formats));
    TEST_CHECK_TRUE(ctx, (formats & RHI_SHADER_FORMAT_SPIRV) != SDL_GPU_COUNT_ZERO);

    TEST_CHECK_OK(ctx, rhi_device_wait_idle(&rhi_dev));
    TEST_CHECK_OK(ctx, rhi_device_destroy_buffer(&rhi_dev, bh));

    TEST_CHECK_OK(ctx, sdl_gpu_device_cleanup(&gpu_dev));
}

static void test_sdl_gpu_device_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, sdl_gpu_device_init(NULL, ctx->allocator, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_device_init(NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    sdl_gpu_device_get_rhi_device(NULL, NULL);
    TEST_CHECK_OK(ctx, sdl_gpu_device_cleanup(NULL));
}

static const TestCaseDesc DEVICE_TEST_CASES[] = {
    { TEST_SDL_GPU_DEVICE_CASE_LIFECYCLE, test_sdl_gpu_device_lifecycle_and_dispatch },
    { TEST_SDL_GPU_DEVICE_CASE_GUARDS, test_sdl_gpu_device_guards }
};

void test_sdl_gpu_device_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL_GPU_DEVICE_SUITE_NAME;
    suite.cases = DEVICE_TEST_CASES;
    suite.case_count = sizeof(DEVICE_TEST_CASES) / sizeof(DEVICE_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
