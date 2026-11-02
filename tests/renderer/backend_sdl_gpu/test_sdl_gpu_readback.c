#include "renderer/backend_sdl_gpu/test_sdl_gpu_readback.h"
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_readback.h"
#include "renderer/rhi/test_rhi_readback_defs.h"
#include "core/core_defs.h"

static void test_headless(TestCaseContext *context)
{
    SdlGpuDevice backend = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(context, sdl_gpu_device_init(&backend, context->allocator, NULL, NULL));
    sdl_gpu_device_get_rhi_device(&backend, &device);
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_BGRA8_UNORM,
        TEST_READBACK_WIDTH, TEST_READBACK_WIDTH, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_COLOR_TARGET};
    RhiTextureHandle handle = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &desc, &handle));
    uint32_t pixels[TEST_READBACK_PIXELS] = {0};
    TEST_CHECK_OK(context, sdl_gpu_read_texture(&backend, handle, pixels, sizeof(pixels)));
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(&backend, handle, pixels, SIZE_ONE), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    backend.lifecycle.is_frame_active = true;
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(&backend, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_CORRUPT_STATE);
    backend.lifecycle.is_frame_active = false;
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(NULL, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, handle));
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(&backend, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_STALE_HANDLE);
    TEST_CHECK_OK(context, sdl_gpu_device_cleanup(&backend));
}

void test_sdl_gpu_readback_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_SDL_READBACK_CASE, test_headless}};
    TestSuiteDesc suite = {TEST_SDL_READBACK_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
