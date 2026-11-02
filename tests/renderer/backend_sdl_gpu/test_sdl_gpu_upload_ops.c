#include "renderer/backend_sdl_gpu/test_sdl_gpu_upload_ops.h"
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_upload_ops.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_upload_ops_defs.h"

static void test_upload_ranges(TestCaseContext *context)
{
    SdlGpuDevice backend = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(context, sdl_gpu_device_init(&backend, context->allocator, NULL, NULL));
    sdl_gpu_device_get_rhi_device(&backend, &device);
    uint32_t payload = SDL_GPU_COUNT_ONE;
    RhiBufferDesc desc = {sizeof(payload), RHI_BUFFER_USAGE_VERTEX};
    RhiBufferHandle buffer = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(context, rhi_device_create_buffer(&device, &desc, &buffer));
    TEST_CHECK_OK(context, sdl_gpu_update_buffer(&backend, buffer, SDL_GPU_INDEX_ZERO, &payload, sizeof(payload)));
    TEST_CHECK_RESULT(context, sdl_gpu_update_buffer(&backend, buffer, SIZE_MAX, &payload, sizeof(payload)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, rhi_device_destroy_buffer(&device, buffer));
    TEST_CHECK_RESULT(context, sdl_gpu_update_buffer(&backend, buffer, SDL_GPU_INDEX_ZERO, &payload, sizeof(payload)), ENGINE_RESULT_ERR_STALE_HANDLE);
    TEST_CHECK_RESULT(context, sdl_gpu_update_texture(NULL, RHI_TEXTURE_HANDLE_INVALID,
        SDL_GPU_INDEX_ZERO, SDL_GPU_INDEX_ZERO, SDL_GPU_INDEX_ZERO, SDL_GPU_INDEX_ZERO,
        SDL_GPU_COUNT_ONE, SDL_GPU_COUNT_ONE, &payload, sizeof(payload)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, sdl_gpu_device_cleanup(&backend));
}

void test_sdl_gpu_upload_ops_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_UPLOAD_OPS_CASE, test_upload_ranges}};
    TestSuiteDesc suite = {TEST_GPU_UPLOAD_OPS_SUITE, cases, sizeof(cases) / sizeof(cases[SDL_GPU_INDEX_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
