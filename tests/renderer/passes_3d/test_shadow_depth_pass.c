#include "renderer/passes_3d/test_shadow_depth_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/shadow_depth_pass.h"
#include "renderer/passes_3d/test_shadow_depth_pass_defs.h"

static void test_shadow_depth_pass_lifecycle_and_calc(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiGraphicsPipelineDesc pipe_desc = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    RhiPipelineHandle pipe = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pipe_desc, &pipe));

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_D32_FLOAT,
        .width = TEST_SHADOW_RES,
        .height = TEST_SHADOW_RES,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tex_desc, &depth_tex));

    ShadowDepthPassDesc desc = {
        .pipeline = pipe,
        .depth_target = depth_tex,
        .resolution = TEST_SHADOW_RES
    };
    ShadowDepthPass pass = {0};
    TEST_CHECK_OK(ctx, shadow_depth_pass_init(&pass, tracked, &device, &desc));

    Vec3 light_dir = vec3_create(TEST_SHADOW_DIR_X, TEST_SHADOW_DIR_Y, TEST_SHADOW_DIR_Z);
    Vec3 min_pt = vec3_create(TEST_SHADOW_BOX_MIN, TEST_SHADOW_BOX_MIN, TEST_SHADOW_BOX_MIN);
    Vec3 max_pt = vec3_create(TEST_SHADOW_BOX_MAX, TEST_SHADOW_BOX_MAX, TEST_SHADOW_BOX_MAX);
    AABB3 bounds = aabb3_create(min_pt, max_pt);

    TEST_CHECK_OK(ctx, shadow_depth_pass_set_light(&pass, light_dir, &bounds));
    TEST_CHECK_TRUE(ctx, pass.vtable.prepare != NULL);
    TEST_CHECK_TRUE(ctx, pass.vtable.execute != NULL);

    TEST_CHECK_OK(ctx, shadow_depth_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_shadow_depth_pass_execute_and_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiGraphicsPipelineDesc pipe_desc = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    RhiPipelineHandle pipe = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pipe_desc, &pipe));

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_D32_FLOAT,
        .width = TEST_SHADOW_RES,
        .height = TEST_SHADOW_RES,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tex_desc, &depth_tex));

    ShadowDepthPassDesc desc = {
        .pipeline = pipe,
        .depth_target = depth_tex,
        .resolution = TEST_SHADOW_RES
    };
    ShadowDepthPass pass = {0};
    TEST_CHECK_OK(ctx, shadow_depth_pass_init(&pass, tracked, &device, &desc));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_SHADOW_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_SHADOW_CMD_CAP));

    RenderGraphContext g_ctx = {
        .device = &device,
        .cmd_list = &cmd_list,
        .queue = &queue
    };

    TEST_CHECK_OK(ctx, shadow_depth_pass_prepare(&pass, &g_ctx));
    TEST_CHECK_SIZE_EQ(ctx, render_queue_count(&queue), (size_t)PASSES_3D_U32_ONE);

    TEST_CHECK_OK(ctx, shadow_depth_pass_execute(&pass, &g_ctx));
    TEST_CHECK_U32_EQ(ctx, shadow_depth_pass_get_draw_call_count(&pass), PASSES_3D_U32_ONE);
    TEST_CHECK_TRUE(ctx, shadow_depth_pass_get_vtable(&pass) != NULL);

    TEST_CHECK_RESULT(ctx, shadow_depth_pass_init(NULL, tracked, &device, &desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, shadow_depth_pass_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, shadow_depth_pass_prepare(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, shadow_depth_pass_execute(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, shadow_depth_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc SHADOW_PASS_CASES[] = {
    { TEST_SHADOW_PASS_CASE_LIFECYCLE, test_shadow_depth_pass_lifecycle_and_calc },
    { TEST_SHADOW_PASS_CASE_EXECUTE, test_shadow_depth_pass_execute_and_guards }
};

void test_shadow_depth_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SHADOW_PASS_SUITE_NAME;
    suite.cases = SHADOW_PASS_CASES;
    suite.case_count = sizeof(SHADOW_PASS_CASES) / sizeof(SHADOW_PASS_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
