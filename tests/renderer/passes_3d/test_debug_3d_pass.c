#include "renderer/passes_3d/test_debug_3d_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/debug_3d_pass.h"
#include "renderer/passes_3d/test_debug_3d_pass_defs.h"

static void test_debug_3d_pass_primitives_and_capacity(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiGraphicsPipelineDesc pipe_desc = { .topology = RHI_PRIMITIVE_TOPOLOGY_LINE_LIST };
    RhiPipelineHandle pipe = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pipe_desc, &pipe));

    RhiTextureDesc c_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_D3D_VIEWPORT_W,
        .height = TEST_D3D_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    RhiTextureHandle color_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &c_desc, &color_tex));

    RhiTextureDesc d_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_D32_FLOAT,
        .width = TEST_D3D_VIEWPORT_W,
        .height = TEST_D3D_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &d_desc, &depth_tex));

    Debug3DPassDesc desc = {
        .pipeline = pipe,
        .color_target = color_tex,
        .depth_target = depth_tex,
        .max_lines = TEST_D3D_MAX_LINES
    };
    Debug3DPass pass = {0};
    TEST_CHECK_OK(ctx, debug_3d_pass_init(&pass, tracked, &device, &desc));

    Vec4 col = vec4_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE);
    Vec3 p0 = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO);
    Vec3 p1 = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);
    TEST_CHECK_OK(ctx, debug_3d_pass_add_line(&pass, p0, p1, col));
    TEST_CHECK_U32_EQ(ctx, debug_3d_pass_get_line_count(&pass), PASSES_3D_U32_ONE);

    AABB3 box = aabb3_create(p0, p1);
    TEST_CHECK_OK(ctx, debug_3d_pass_add_box(&pass, box, col));
    TEST_CHECK_U32_EQ(ctx, debug_3d_pass_get_line_count(&pass), PASSES_3D_U32_ONE + DEBUG_3D_BOX_LINE_COUNT);

    Ray3 ray = ray3_create(p0, vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO));
    TEST_CHECK_OK(ctx, debug_3d_pass_add_ray(&pass, ray, TEST_D3D_RAY_LEN, col));
    TEST_CHECK_U32_EQ(ctx, debug_3d_pass_get_line_count(&pass), PASSES_3D_U32_ONE + DEBUG_3D_BOX_LINE_COUNT + PASSES_3D_U32_ONE);

    Transform3D trans = transform3d_identity();
    TEST_CHECK_OK(ctx, debug_3d_pass_add_axes(&pass, &trans, TEST_D3D_AXIS_LEN));
    TEST_CHECK_U32_EQ(ctx, debug_3d_pass_get_line_count(&pass), PASSES_3D_U32_ONE + DEBUG_3D_BOX_LINE_COUNT + PASSES_3D_U32_ONE + DEBUG_3D_AXES_LINE_COUNT);

    TEST_CHECK_OK(ctx, debug_3d_pass_clear(&pass));
    TEST_CHECK_U32_EQ(ctx, debug_3d_pass_get_line_count(&pass), PASSES_3D_U32_ZERO);

    TEST_CHECK_OK(ctx, debug_3d_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_debug_3d_pass_render_and_clear(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiGraphicsPipelineDesc pipe_desc = { .topology = RHI_PRIMITIVE_TOPOLOGY_LINE_LIST };
    RhiPipelineHandle pipe = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pipe_desc, &pipe));

    RhiTextureDesc c_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_D3D_VIEWPORT_W,
        .height = TEST_D3D_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    RhiTextureHandle color_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &c_desc, &color_tex));

    RhiTextureDesc d_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_D32_FLOAT,
        .width = TEST_D3D_VIEWPORT_W,
        .height = TEST_D3D_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &d_desc, &depth_tex));

    Debug3DPassDesc desc = {
        .pipeline = pipe,
        .color_target = color_tex,
        .depth_target = depth_tex,
        .max_lines = TEST_D3D_MAX_LINES
    };
    Debug3DPass pass = {0};
    TEST_CHECK_OK(ctx, debug_3d_pass_init(&pass, tracked, &device, &desc));

    Vec4 col = vec4_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE);
    Vec3 p0 = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO);
    Vec3 p1 = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);
    TEST_CHECK_OK(ctx, debug_3d_pass_add_line(&pass, p0, p1, col));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_D3D_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_D3D_CMD_CAP));

    RenderGraphContext g_ctx = {
        .device = &device,
        .cmd_list = &cmd_list,
        .queue = &queue
    };

    TEST_CHECK_OK(ctx, debug_3d_pass_prepare(&pass, &g_ctx));
    TEST_CHECK_SIZE_EQ(ctx, render_queue_count(&queue), (size_t)PASSES_3D_U32_ONE);

    TEST_CHECK_OK(ctx, debug_3d_pass_execute(&pass, &g_ctx));
    TEST_CHECK_U32_EQ(ctx, debug_3d_pass_get_draw_call_count(&pass), PASSES_3D_U32_ONE);

    TEST_CHECK_RESULT(ctx, debug_3d_pass_init(NULL, tracked, &device, &desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, debug_3d_pass_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, debug_3d_pass_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, debug_3d_pass_add_line(NULL, p0, p1, col), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, debug_3d_pass_prepare(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, debug_3d_pass_execute(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, debug_3d_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc DEBUG_3D_PASS_CASES[] = {
    { TEST_DEBUG_3D_PASS_CASE_PRIMITIVES, test_debug_3d_pass_primitives_and_capacity },
    { TEST_DEBUG_3D_PASS_CASE_RENDER, test_debug_3d_pass_render_and_clear }
};

void test_debug_3d_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DEBUG_3D_PASS_SUITE_NAME;
    suite.cases = DEBUG_3D_PASS_CASES;
    suite.case_count = sizeof(DEBUG_3D_PASS_CASES) / sizeof(DEBUG_3D_PASS_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
