#include "renderer/backend_mock_rhi/test_mock_rhi_texture_io.h"
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_texture_io.h"
#include "renderer/rhi/test_rhi_readback_defs.h"
#include "core/core_defs.h"

static void test_texture_io(TestCaseContext *context)
{
    MockRhiDevice device = {0};
    TEST_CHECK_OK(context, mock_rhi_device_init(&device, context->allocator));
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_BGRA8_UNORM,
        TEST_READBACK_WIDTH, TEST_READBACK_WIDTH, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_COLOR_TARGET};
    RhiTextureHandle handle = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(context, mock_resource_pool_create_texture(&device.pool, &desc, &handle));
    uint32_t pixels[TEST_READBACK_PIXELS] = {0};
    TEST_CHECK_OK(context, mock_rhi_read_texture(&device, handle, pixels, sizeof(pixels)));
    TEST_CHECK_RESULT(context, mock_rhi_read_texture(&device, handle, pixels, SIZE_ONE), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(context, mock_rhi_read_texture(NULL, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    device.is_frame_active = true;
    TEST_CHECK_RESULT(context, mock_rhi_read_texture(&device, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_CORRUPT_STATE);
    device.is_frame_active = false;
    TEST_CHECK_OK(context, mock_rhi_update_texture(&device, handle, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
        desc.width, desc.height, pixels, TEST_READBACK_WIDTH * sizeof(uint32_t)));
    TEST_CHECK_OK(context, mock_resource_pool_destroy_texture(&device.pool, handle));
    TEST_CHECK_RESULT(context, mock_rhi_read_texture(&device, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_STALE_HANDLE);
    TEST_CHECK_OK(context, mock_rhi_device_cleanup(&device));
}

void test_mock_rhi_texture_io_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MOCK_TEXTURE_IO_CASE, test_texture_io}};
    TestSuiteDesc suite = {TEST_MOCK_TEXTURE_IO_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
