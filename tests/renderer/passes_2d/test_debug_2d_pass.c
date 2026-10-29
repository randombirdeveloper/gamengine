#include "renderer/passes_2d/test_debug_2d_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_2d/debug_2d_pass.h"
#include "renderer/passes_2d/test_debug_2d_pass_defs.h"

static void test_setup_common_debug_objects(
    TestCaseContext *ctx,
    Allocator *allocator,
    MockRhiDevice *mock_dev,
    RhiDevice *device,
    RhiPipelineHandle *pipe,
    RhiTextureHandle *color_tex)
{
    TEST_CHECK_OK(ctx, mock_rhi_device_init(mock_dev, allocator));
    mock_rhi_device_get_rhi_device(mock_dev, device);

    RhiGraphicsPipelineDesc pipe_desc = { .topology = RHI_PRIMITIVE_TOPOLOGY_LINE_LIST };
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(device, &pipe_desc, pipe));

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_D2D_VIEWPORT_W, .height = (uint32_t)TEST_D2D_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(device, &tex_desc, color_tex));
}

static void test_debug_2d_primitives_and_capacity(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiTextureHandle color_tex = {0};
    test_setup_common_debug_objects(ctx, tracked, &mock_dev, &device, &pipe, &color_tex);

    Debug2DPassDesc desc = {
        .pipeline = pipe, .color_target = color_tex, .max_lines = TEST_D2D_MAX_LINES
    };
    Debug2DPass pass = {0};
    TEST_CHECK_OK(ctx, debug_2d_pass_init(&pass, tracked, &device, &desc));

    Vec4 col = vec4_create(1.0f, 0.0f, 0.0f, 1.0f);
    TEST_CHECK_OK(ctx, debug_2d_pass_add_line(&pass, vec3_create(0.0f, 0.0f, 0.0f), vec3_create(10.0f, 10.0f, 0.0f), col));
    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_line_count(&pass), 1U);

    TEST_CHECK_OK(ctx, debug_2d_pass_add_box(&pass, vec3_create(0.0f, 0.0f, 0.0f), vec2_create(5.0f, 5.0f), col));
    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_line_count(&pass), 5U);

    AABB3 box = aabb3_create(vec3_create(-2.0f, -2.0f, 0.0f), vec3_create(2.0f, 2.0f, 0.0f));
    TEST_CHECK_OK(ctx, debug_2d_pass_add_aabb(&pass, box, col));
    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_line_count(&pass), 9U);

    TEST_CHECK_OK(ctx, debug_2d_pass_add_circle(&pass, vec3_create(0.0f, 0.0f, 0.0f), 10.0f, col));
    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_line_count(&pass), 25U);

    Ray3 ray = ray3_create(vec3_create(0.0f, 0.0f, 0.0f), vec3_create(1.0f, 0.0f, 0.0f));
    TEST_CHECK_OK(ctx, debug_2d_pass_add_ray(&pass, ray, 50.0f, col));
    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_line_count(&pass), 26U);

    debug_2d_pass_set_enabled(&pass, false);
    TEST_CHECK_FALSE(ctx, debug_2d_pass_is_enabled(&pass));
    TEST_CHECK_OK(ctx, debug_2d_pass_add_line(&pass, vec3_create(0.0f, 0.0f, 0.0f), vec3_create(1.0f, 1.0f, 0.0f), col));
    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_line_count(&pass), 26U);

    debug_2d_pass_set_enabled(&pass, true);
    TEST_CHECK_OK(ctx, debug_2d_pass_clear(&pass));
    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_line_count(&pass), 0U);

    TEST_CHECK_OK(ctx, debug_2d_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_debug_2d_render_and_clear(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiTextureHandle color_tex = {0};
    test_setup_common_debug_objects(ctx, tracked, &mock_dev, &device, &pipe, &color_tex);

    Debug2DPassDesc desc = {
        .pipeline = pipe, .color_target = color_tex, .max_lines = TEST_D2D_MAX_LINES
    };
    Debug2DPass pass = {0};
    TEST_CHECK_OK(ctx, debug_2d_pass_init(&pass, tracked, &device, &desc));

    Vec4 col = vec4_create(1.0f, 1.0f, 0.0f, 1.0f);
    TEST_CHECK_OK(ctx, debug_2d_pass_add_line(&pass, vec3_create(0.0f, 0.0f, 0.0f), vec3_create(100.0f, 100.0f, 0.0f), col));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_D2D_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_D2D_CMD_CAP));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .queue = &queue };
    TEST_CHECK_OK(ctx, debug_2d_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, debug_2d_pass_execute(&pass, &graph_ctx));

    TEST_CHECK_U32_EQ(ctx, debug_2d_pass_get_draw_call_count(&pass), 1U);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, debug_2d_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc DEBUG_2D_CASES[] = {
    { TEST_DEBUG_2D_CASE_PRIMITIVES, test_debug_2d_primitives_and_capacity },
    { TEST_DEBUG_2D_CASE_RENDER, test_debug_2d_render_and_clear }
};

void test_debug_2d_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_DEBUG_2D_SUITE,
        .cases = DEBUG_2D_CASES,
        .case_count = sizeof(DEBUG_2D_CASES) / sizeof(DEBUG_2D_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
