#include "renderer/rhi/test_rhi_readback.h"
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/rhi/rhi_readback.h"
#include "renderer/rhi/test_rhi_readback_defs.h"
#include "core/core_defs.h"

static void test_readback(TestCaseContext *context)
{
    MockRhiDevice mock = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(context, mock_rhi_device_init(&mock, context->allocator));
    mock_rhi_device_get_rhi_device(&mock, &device);
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_BGRA8_UNORM,
        TEST_READBACK_WIDTH, TEST_READBACK_WIDTH, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_COLOR_TARGET};
    RhiTextureHandle texture = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &desc, &texture));
    uint32_t pixels[TEST_READBACK_PIXELS] = {0};
    TEST_CHECK_OK(context, rhi_device_read_texture(&device, texture, pixels, sizeof(pixels)));
    TEST_CHECK_RESULT(context, rhi_device_read_texture(NULL, texture, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, rhi_device_read_texture(&device, RHI_TEXTURE_HANDLE_INVALID, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, rhi_device_read_texture(&device, texture, NULL, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, rhi_device_read_texture(&device, texture, pixels, SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, texture));
    TEST_CHECK_OK(context, mock_rhi_device_cleanup(&mock));
}

void test_rhi_readback_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_READBACK_CASE, test_readback}};
    TestSuiteDesc suite = {TEST_READBACK_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
