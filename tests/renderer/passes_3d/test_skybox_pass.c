#include "renderer/passes_3d/test_skybox_pass.h"
#include <string.h>
#include "assets/mesh_3d_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/skybox_pass.h"
#include "renderer/passes_3d/test_skybox_pass_defs.h"

static void test_skybox_pass_lifecycle_and_cubemap(TestCaseContext *ctx)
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
        .width = TEST_SKY_VIEWPORT_W,
        .height = TEST_SKY_VIEWPORT_H,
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
        .width = TEST_SKY_VIEWPORT_W,
        .height = TEST_SKY_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &d_desc, &depth_tex));

    RhiTextureDesc cube_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_CUBE,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_SKY_CUBE_RES,
        .height = TEST_SKY_CUBE_RES,
        .layer_count = CUBEMAP_FACE_COUNT,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle cube_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &cube_desc, &cube_tex));

    SkyboxPassDesc desc = {
        .pipeline = pipe,
        .color_target = color_tex,
        .depth_target = depth_tex,
        .cubemap = cube_tex
    };
    SkyboxPass pass = {0};
    TEST_CHECK_OK(ctx, skybox_pass_init(&pass, tracked, &device, &desc));

    TEST_CHECK_OK(ctx, skybox_pass_set_cubemap(&pass, cube_tex));
    TEST_CHECK_TRUE(ctx, skybox_pass_get_vtable(&pass) != NULL);

    TEST_CHECK_OK(ctx, skybox_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, cube_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_skybox_pass_execute_and_guards(TestCaseContext *ctx)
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
        .width = TEST_SKY_VIEWPORT_W,
        .height = TEST_SKY_VIEWPORT_H,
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
        .width = TEST_SKY_VIEWPORT_W,
        .height = TEST_SKY_VIEWPORT_H,
        .layer_count = PASSES_3D_U32_ONE,
        .mip_levels = PASSES_3D_U32_ONE,
        .sample_count = PASSES_3D_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET
    };
    RhiTextureHandle depth_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &d_desc, &depth_tex));

    SkyboxPassDesc desc = {
        .pipeline = pipe,
        .color_target = color_tex,
        .depth_target = depth_tex,
        .cubemap = {0}
    };
    SkyboxPass pass = {0};
    TEST_CHECK_OK(ctx, skybox_pass_init(&pass, tracked, &device, &desc));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_SKY_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_SKY_CMD_CAP));

    RenderGraphContext g_ctx = {
        .device = &device,
        .cmd_list = &cmd_list,
        .queue = &queue
    };

    TEST_CHECK_OK(ctx, skybox_pass_prepare(&pass, &g_ctx));
    TEST_CHECK_SIZE_EQ(ctx, render_queue_count(&queue), (size_t)PASSES_3D_U32_ONE);

    TEST_CHECK_OK(ctx, skybox_pass_execute(&pass, &g_ctx));
    TEST_CHECK_U32_EQ(ctx, skybox_pass_get_draw_call_count(&pass), PASSES_3D_U32_ONE);

    TEST_CHECK_RESULT(ctx, skybox_pass_init(NULL, tracked, &device, &desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skybox_pass_set_cubemap(NULL, color_tex), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skybox_pass_prepare(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skybox_pass_execute(NULL, &g_ctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, skybox_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, depth_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc SKYBOX_PASS_CASES[] = {
    { TEST_SKYBOX_PASS_CASE_LIFECYCLE, test_skybox_pass_lifecycle_and_cubemap },
    { TEST_SKYBOX_PASS_CASE_EXECUTE, test_skybox_pass_execute_and_guards }
};

void test_skybox_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SKYBOX_PASS_SUITE_NAME;
    suite.cases = SKYBOX_PASS_CASES;
    suite.case_count = sizeof(SKYBOX_PASS_CASES) / sizeof(SKYBOX_PASS_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
