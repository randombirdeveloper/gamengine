#include "renderer/core/test_framebuffer_present_pass.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/core/framebuffer_present_pass.h"
#include "renderer/core/test_framebuffer_present_pass_defs.h"

static void test_framebuffer_present_pass_lifecycle(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));
    RhiDevice dev;
    mock_rhi_device_get_rhi_device(&mock_dev, &dev);

    FramebufferPresentPassConfig cfg = {
        .width = TEST_FBP_WIDTH,
        .height = TEST_FBP_HEIGHT,
        .use_linear_filter = false
    };
    FramebufferPresentPass pass;
    TEST_CHECK_OK(ctx, framebuffer_present_pass_init(&pass, ctx->allocator, &dev, &cfg));
    TEST_CHECK_TRUE(ctx, pass.is_initialized);
    TEST_CHECK_U32_EQ(ctx, pass.current_width, TEST_FBP_WIDTH);
    TEST_CHECK_U32_EQ(ctx, pass.current_height, TEST_FBP_HEIGHT);
    TEST_CHECK_TRUE(ctx, !pass.use_linear_filter);

    uint32_t pixels_640[TEST_FBP_WIDTH * TEST_FBP_HEIGHT] = {0};
    TEST_CHECK_OK(ctx, framebuffer_present_pass_update_pixels(&pass, pixels_640, TEST_FBP_WIDTH, TEST_FBP_HEIGHT));

    uint32_t pixels_800[TEST_FBP_NEW_WIDTH * TEST_FBP_NEW_HEIGHT] = {0};
    TEST_CHECK_OK(ctx, framebuffer_present_pass_update_pixels(&pass, pixels_800, TEST_FBP_NEW_WIDTH, TEST_FBP_NEW_HEIGHT));
    TEST_CHECK_U32_EQ(ctx, pass.current_width, TEST_FBP_NEW_WIDTH);
    TEST_CHECK_U32_EQ(ctx, pass.current_height, TEST_FBP_NEW_HEIGHT);

    TEST_CHECK_OK(ctx, framebuffer_present_pass_set_filter(&pass, true));
    TEST_CHECK_TRUE(ctx, pass.use_linear_filter);

    RhiCmdList cmd_list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, ctx->allocator, TEST_FBP_CMD_CAPACITY));

    RhiTextureDesc tgt_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FBP_NEW_WIDTH,
        .height = TEST_FBP_NEW_HEIGHT,
        .layer_count = FRAMEBUFFER_PRESENT_INSTANCE_ONE,
        .mip_levels = FRAMEBUFFER_PRESENT_INSTANCE_ONE,
        .sample_count = FRAMEBUFFER_PRESENT_INSTANCE_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    RhiTextureHandle target_tex = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&dev, &tgt_desc, &target_tex));

    TEST_CHECK_OK(ctx, framebuffer_present_pass_render(&pass, &cmd_list, target_tex, TEST_FBP_NEW_WIDTH, TEST_FBP_NEW_HEIGHT));
    TEST_CHECK_TRUE(ctx, cmd_list.command_count > FRAMEBUFFER_PRESENT_INDEX_ZERO);

    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&dev, target_tex));
    engine_result_ignore(rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, framebuffer_present_pass_cleanup(&pass));
    TEST_CHECK_TRUE(ctx, !pass.is_initialized);
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static void test_framebuffer_present_pass_guards(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));
    RhiDevice dev;
    mock_rhi_device_get_rhi_device(&mock_dev, &dev);

    FramebufferPresentPass pass;
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_init(NULL, ctx->allocator, &dev, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_init(&pass, NULL, &dev, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_init(&pass, ctx->allocator, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint32_t dummy = FRAMEBUFFER_PRESENT_INDEX_ZERO;
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_update_pixels(NULL, &dummy, TEST_FBP_WIDTH, TEST_FBP_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_update_pixels(&pass, NULL, TEST_FBP_WIDTH, TEST_FBP_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_update_pixels(&pass, &dummy, FRAMEBUFFER_PRESENT_DIM_ZERO, TEST_FBP_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_update_pixels(&pass, &dummy, TEST_FBP_WIDTH, FRAMEBUFFER_PRESENT_DIM_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiCmdList cmd_list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, ctx->allocator, TEST_FBP_CMD_CAPACITY));
    RhiTextureHandle target_tex = {0};
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_render(NULL, &cmd_list, target_tex, TEST_FBP_WIDTH, TEST_FBP_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_render(&pass, NULL, target_tex, TEST_FBP_WIDTH, TEST_FBP_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_render(&pass, &cmd_list, target_tex, FRAMEBUFFER_PRESENT_DIM_ZERO, TEST_FBP_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_render(&pass, &cmd_list, target_tex, TEST_FBP_WIDTH, FRAMEBUFFER_PRESENT_DIM_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    engine_result_ignore(rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_set_filter(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, framebuffer_present_pass_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static const TestCaseDesc FBP_TEST_CASES[] = {
    { TEST_FBP_CASE_LIFECYCLE, test_framebuffer_present_pass_lifecycle },
    { TEST_FBP_CASE_GUARDS, test_framebuffer_present_pass_guards }
};

void test_framebuffer_present_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FBP_SUITE_NAME;
    suite.cases = FBP_TEST_CASES;
    suite.case_count = sizeof(FBP_TEST_CASES) / sizeof(FBP_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}