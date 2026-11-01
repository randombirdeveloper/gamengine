#include "renderer/backend_mock_rhi/test_mock_rhi_device.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_device_defs.h"

static void test_mock_rhi_device_lifecycle_and_dispatch(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, mock_rhi_device_get_total_active_resources(&mock_dev), MOCK_RHI_COUNT_ZERO);

    RhiDevice dev;
    mock_rhi_device_get_rhi_device(&mock_dev, &dev);

    RhiBufferDesc b_desc = {
        .size_bytes = TEST_MOCK_DEV_BUF_SIZE,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    RhiBufferHandle b_handle = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&dev, &b_desc, &b_handle));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(b_handle));
    TEST_CHECK_U32_EQ(ctx, mock_rhi_device_get_total_active_resources(&mock_dev), MOCK_RHI_COUNT_ONE);

    RhiTextureDesc t_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_MOCK_DEV_TEX_SIZE,
        .height = TEST_MOCK_DEV_TEX_SIZE,
        .layer_count = MOCK_RHI_COUNT_ONE,
        .mip_levels = MOCK_RHI_COUNT_ONE,
        .sample_count = MOCK_RHI_COUNT_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle t_handle = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&dev, &t_desc, &t_handle));
    TEST_CHECK_TRUE(ctx, rhi_texture_handle_is_valid(t_handle));

    RhiTextureHandle sw_handle = RHI_TEXTURE_HANDLE_INVALID;
    uint32_t sw_w = TEST_MOCK_DEV_SLOT_ZERO;
    uint32_t sw_h = TEST_MOCK_DEV_SLOT_ZERO;
    TEST_CHECK_OK(ctx, rhi_device_acquire_swapchain_texture(&dev, &sw_handle, &sw_w, &sw_h));
    TEST_CHECK_TRUE(ctx, rhi_texture_handle_is_valid(sw_handle));
    TEST_CHECK_U32_EQ(ctx, sw_w, MOCK_RHI_SWAPCHAIN_WIDTH);
    TEST_CHECK_U32_EQ(ctx, sw_h, MOCK_RHI_SWAPCHAIN_HEIGHT);

    TEST_CHECK_OK(ctx, rhi_device_destroy_buffer(&dev, b_handle));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&dev, t_handle));
    TEST_CHECK_U32_EQ(ctx, mock_rhi_device_get_total_active_resources(&mock_dev), MOCK_RHI_COUNT_ZERO);

    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static void test_mock_rhi_device_leak_detection(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));

    RhiDevice dev;
    mock_rhi_device_get_rhi_device(&mock_dev, &dev);

    RhiBufferDesc b_desc = {
        .size_bytes = TEST_MOCK_DEV_BUF_SIZE,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    RhiBufferHandle b_handle = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&dev, &b_desc, &b_handle));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(b_handle));

    TEST_CHECK_RESULT(ctx, mock_rhi_device_cleanup(&mock_dev), ENGINE_RESULT_ERR_CORRUPT_STATE);
}

static void test_mock_rhi_device_failure_injection(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));

    RhiDevice dev;
    mock_rhi_device_get_rhi_device(&mock_dev, &dev);

    mock_dev.fail_buffer_alloc = true;
    RhiBufferDesc b_desc = {
        .size_bytes = TEST_MOCK_DEV_BUF_SIZE,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    RhiBufferHandle b_handle = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_RESULT(ctx, rhi_device_create_buffer(&dev, &b_desc, &b_handle), ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE);
    mock_dev.fail_buffer_alloc = false;

    mock_dev.fail_texture_alloc = true;
    RhiTextureDesc t_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_MOCK_DEV_TEX_SIZE,
        .height = TEST_MOCK_DEV_TEX_SIZE,
        .layer_count = MOCK_RHI_COUNT_ONE,
        .mip_levels = MOCK_RHI_COUNT_ONE,
        .sample_count = MOCK_RHI_COUNT_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle t_handle = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_RESULT(ctx, rhi_device_create_texture(&dev, &t_desc, &t_handle), ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE);
    mock_dev.fail_texture_alloc = false;

    mock_dev.fail_submit = true;
    RhiCmdList cmd_list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, ctx->allocator, MOCK_RHI_COUNT_ONE));
    TEST_CHECK_RESULT(ctx, rhi_device_submit_command_list(&dev, &cmd_list), ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE);
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    mock_dev.fail_submit = false;

    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static void test_mock_rhi_device_frame_lifecycle(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));

    RhiDevice dev;
    mock_rhi_device_get_rhi_device(&mock_dev, &dev);

    RhiFrameInfo info = {0};
    TEST_CHECK_RESULT(ctx, rhi_device_get_frame_info(&dev, &info), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_device_end_frame(&dev), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, rhi_device_begin_frame(&dev, &info));
    TEST_CHECK_TRUE(ctx, info.is_renderable);
    TEST_CHECK_U32_EQ(ctx, info.width, MOCK_RHI_SWAPCHAIN_WIDTH);
    TEST_CHECK_U32_EQ(ctx, info.height, MOCK_RHI_SWAPCHAIN_HEIGHT);
    TEST_CHECK_U64_EQ(ctx, info.frame_index, 0);

    RhiFrameInfo info2 = {0};
    TEST_CHECK_OK(ctx, rhi_device_get_frame_info(&dev, &info2));
    TEST_CHECK_TRUE(ctx, info2.is_renderable);

    RhiCmdList cmd_list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, ctx->allocator, MOCK_RHI_COUNT_ONE));
    TEST_CHECK_OK(ctx, rhi_device_submit_command_list(&dev, &cmd_list));
    TEST_CHECK_OK(ctx, rhi_device_end_frame(&dev));

    mock_dev.fail_acquire = true;
    TEST_CHECK_RESULT(ctx, rhi_device_begin_frame(&dev, &info), ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE);
    mock_dev.fail_acquire = false;

    mock_dev.simulate_minimized = true;
    TEST_CHECK_OK(ctx, rhi_device_begin_frame(&dev, &info));
    TEST_CHECK_TRUE(ctx, !info.is_renderable);
    TEST_CHECK_U32_EQ(ctx, info.width, 0);
    TEST_CHECK_U32_EQ(ctx, info.height, 0);
    TEST_CHECK_OK(ctx, rhi_device_submit_command_list(&dev, &cmd_list));
    TEST_CHECK_OK(ctx, rhi_device_end_frame(&dev));
    mock_dev.simulate_minimized = false;

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static const TestCaseDesc MOCK_DEV_CASES[] = {
    { TEST_MOCK_DEVICE_CASE_LIFECYCLE, test_mock_rhi_device_lifecycle_and_dispatch },
    { TEST_MOCK_DEVICE_CASE_LEAK, test_mock_rhi_device_leak_detection },
    { TEST_MOCK_DEVICE_CASE_FAILURE, test_mock_rhi_device_failure_injection },
    { TEST_MOCK_DEVICE_CASE_FRAME_LIFECYCLE, test_mock_rhi_device_frame_lifecycle }
};

void test_mock_rhi_device_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MOCK_DEVICE_SUITE_NAME;
    suite.cases = MOCK_DEV_CASES;
    suite.case_count = sizeof(MOCK_DEV_CASES) / sizeof(MOCK_DEV_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
