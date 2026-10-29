#include "renderer/passes_3d/test_forward_lit_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/forward_lit_pass.h"
#include "renderer/passes_3d/test_forward_lit_pass_defs.h"

static void test_forward_lit_pass_lifecycle_and_ambient(TestCaseContext *ctx)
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

    RhiTextureDesc c_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FWD_VIEWPORT_W,
        .height = TEST_FWD_VIEWPORT_H,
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
        .width = TEST_FWD_VIEWPORT_W,
        .height = TEST_FWD_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &d_desc, &depth_tex));

    ForwardLitPassDesc desc = {
        .pipeline = pipe,
        .color_target = color_tex,
        .depth_target = depth_tex,
        .ambient_color = vec3_create(TEST_FWD_AMBIENT_R, TEST_FWD_AMBIENT_G, TEST_FWD_AMBIENT_B),
        .ambient_intensity = TEST_FWD_AMBIENT_INTENSITY
    };
    ForwardLitPass pass = {0};
    TEST_CHECK_OK(ctx, forward_lit_pass_init(&pass, tracked, &device, &desc));
    TEST_CHECK_FLOAT_NEAR(ctx, pass.ambient_intensity, TEST_FWD_AMBIENT_INTENSITY, TEST_FWD_EPSILON);

    Vec3 new_ambient = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);
    TEST_CHECK_OK(ctx, forward_lit_pass_set_ambient(&pass, new_ambient, PASSES_3D_FLOAT_ONE));
    TEST_CHECK_FLOAT_NEAR(ctx, pass.ambient_intensity, PASSES_3D_FLOAT_ONE, TEST_FWD_EPSILON);

    TEST_CHECK_OK(ctx, forward_lit_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_forward_lit_pass_execute_and_guards(TestCaseContext *ctx)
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

    RhiTextureDesc c_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FWD_VIEWPORT_W,
        .height = TEST_FWD_VIEWPORT_H,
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
        .width = TEST_FWD_VIEWPORT_W,
        .height = TEST_FWD_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &d_desc, &depth_tex));

    ForwardLitPassDesc desc = {
        .pipeline = pipe,
        .color_target = color_tex,
        .depth_target = depth_tex,
        .ambient_color = vec3_create(TEST_FWD_AMBIENT_R, TEST_FWD_AMBIENT_G, TEST_FWD_AMBIENT_B),
        .ambient_intensity = TEST_FWD_AMBIENT_INTENSITY
    };
    ForwardLitPass pass = {0};
    TEST_CHECK_OK(ctx, forward_lit_pass_init(&pass, tracked, &device, &desc));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_FWD_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_FWD_CMD_CAP));

    RenderGraphContext g_ctx = {
        .device = &device,
        .cmd_list = &cmd_list,
        .queue = &queue
    };

    TEST_CHECK_OK(ctx, forward_lit_pass_prepare(&pass, &g_ctx));
    TEST_CHECK_SIZE_EQ(ctx, render_queue_count(&queue), (size_t)PASSES_3D_U32_ONE);

    TEST_CHECK_OK(ctx, forward_lit_pass_execute(&pass, &g_ctx));
    TEST_CHECK_U32_EQ(ctx, forward_lit_pass_get_draw_call_count(&pass), PASSES_3D_U32_ONE);
    TEST_CHECK_TRUE(ctx, forward_lit_pass_get_vtable(&pass) != NULL);

    StaticMesh3DComponent mesh_comp = {0};
    mesh_comp.visible = true;
    Transform3D tf = transform3d_identity();
    TEST_CHECK_OK(ctx, forward_lit_pass_submit_mesh(&pass, &mesh_comp, &tf));
    TEST_CHECK_OK(ctx, forward_lit_pass_clear(&pass));

    Vec3 clr = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);
    TEST_CHECK_RESULT(ctx, forward_lit_pass_init(NULL, tracked, &device, &desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, forward_lit_pass_set_ambient(NULL, clr, PASSES_3D_FLOAT_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, forward_lit_pass_set_ambient(&pass, clr, TEST_FWD_BAD_NEG), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, forward_lit_pass_prepare(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, forward_lit_pass_execute(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, forward_lit_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc FORWARD_PASS_CASES[] = {
    { TEST_FORWARD_PASS_CASE_LIFECYCLE, test_forward_lit_pass_lifecycle_and_ambient },
    { TEST_FORWARD_PASS_CASE_EXECUTE, test_forward_lit_pass_execute_and_guards }
};

void test_forward_lit_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FORWARD_PASS_SUITE_NAME;
    suite.cases = FORWARD_PASS_CASES;
    suite.case_count = sizeof(FORWARD_PASS_CASES) / sizeof(FORWARD_PASS_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
