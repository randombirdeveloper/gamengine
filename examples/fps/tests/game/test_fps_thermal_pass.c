#include "game/test_fps_thermal_pass.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_thermal_pass.h"
#include "game/test_fps_thermal_pass_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

static void test_thermal_invalid(TestCaseContext *ctx)
{
    FpsThermalTelemetry telem = { .zoom_x = TEST_FPS_THERMAL_BLEND, .temp_c = TEST_FPS_THERMAL_TEMP_VAL, .mode = INDEX_FIRST };

    TEST_CHECK_RESULT(ctx, fps_thermal_pass_draw_optics(NULL, TEST_FPS_THERMAL_SCREEN_W, TEST_FPS_THERMAL_SCREEN_H, TEST_FPS_THERMAL_BLEND, INDEX_FIRST), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_thermal_pass_draw_optics((FpsUiRenderer *)1, 0.0f, TEST_FPS_THERMAL_DUMMY_DIM, TEST_FPS_THERMAL_BLEND, INDEX_FIRST), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_thermal_pass_draw_reticle(NULL, TEST_FPS_THERMAL_SCREEN_W, TEST_FPS_THERMAL_SCREEN_H, TEST_FPS_THERMAL_BLEND, &telem), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_thermal_pass_draw_reticle((FpsUiRenderer *)1, TEST_FPS_THERMAL_SCREEN_W, TEST_FPS_THERMAL_SCREEN_H, TEST_FPS_THERMAL_BLEND, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_thermal_pass_draw_heat_target(NULL, (Vec2){0}, TEST_FPS_THERMAL_DUMMY_SIZE, TEST_FPS_THERMAL_DUMMY_SIZE, INDEX_FIRST, TEST_FPS_THERMAL_BLEND), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_thermal_optics(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiPipelineHandle pipe = {0};
    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pd, &pipe));

    RhiSamplerHandle sampler = {0};
    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&device, &sd, &sampler));

    RhiTextureHandle white = {0};
    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FPS_THERMAL_TEX_DIM, .height = TEST_FPS_THERMAL_TEX_DIM,
        .layer_count = TEST_FPS_THERMAL_U32_ONE, .mip_levels = TEST_FPS_THERMAL_U32_ONE, .sample_count = TEST_FPS_THERMAL_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &white));

    FpsUiRendererDesc rdesc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_THERMAL_SCREEN_W, .canvas_height = TEST_FPS_THERMAL_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &rdesc));

    uint32_t count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_thermal_pass_draw_optics(&r, TEST_FPS_THERMAL_SCREEN_W, TEST_FPS_THERMAL_SCREEN_H, TEST_FPS_THERMAL_BLEND, FPS_BINOCULARS_MODE_WHITE_HOT));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_thermal_reticle(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiPipelineHandle pipe = {0};
    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pd, &pipe));

    RhiSamplerHandle sampler = {0};
    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&device, &sd, &sampler));

    RhiTextureHandle white = {0};
    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FPS_THERMAL_TEX_DIM, .height = TEST_FPS_THERMAL_TEX_DIM,
        .layer_count = TEST_FPS_THERMAL_U32_ONE, .mip_levels = TEST_FPS_THERMAL_U32_ONE, .sample_count = TEST_FPS_THERMAL_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &white));

    FpsUiRendererDesc rdesc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_THERMAL_SCREEN_W, .canvas_height = TEST_FPS_THERMAL_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &rdesc));

    FpsThermalTelemetry telem = {
        .zoom_x = FPS_BINOCULARS_ZOOM_4X, .temp_c = TEST_FPS_THERMAL_TEMP_VAL2, .mode = FPS_BINOCULARS_MODE_WHITE_HOT,
        .battery_pct = TEST_FPS_THERMAL_BATTERY_VAL, .yaw_degrees = TEST_FPS_THERMAL_YAW_VAL
    };

    uint32_t count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_thermal_pass_draw_reticle(&r, TEST_FPS_THERMAL_SCREEN_W, TEST_FPS_THERMAL_SCREEN_H, TEST_FPS_THERMAL_BLEND, &telem));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_thermal_target(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiPipelineHandle pipe = {0};
    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pd, &pipe));

    RhiSamplerHandle sampler = {0};
    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&device, &sd, &sampler));

    RhiTextureHandle white = {0};
    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FPS_THERMAL_TEX_DIM, .height = TEST_FPS_THERMAL_TEX_DIM,
        .layer_count = TEST_FPS_THERMAL_U32_ONE, .mip_levels = TEST_FPS_THERMAL_U32_ONE, .sample_count = TEST_FPS_THERMAL_U32_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &white));

    FpsUiRendererDesc rdesc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_THERMAL_SCREEN_W, .canvas_height = TEST_FPS_THERMAL_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &rdesc));

    uint32_t count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_thermal_pass_draw_heat_target(&r, (Vec2){ TEST_FPS_THERMAL_TARGET_X, TEST_FPS_THERMAL_TARGET_Y }, TEST_FPS_THERMAL_TARGET_W, TEST_FPS_THERMAL_TARGET_H, FPS_BINOCULARS_MODE_WHITE_HOT, TEST_FPS_THERMAL_BLEND));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

void test_fps_thermal_pass_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_THERMAL_PASS_CASE_INVALID, test_thermal_invalid },
        { TEST_FPS_THERMAL_PASS_CASE_OPTICS, test_thermal_optics },
        { TEST_FPS_THERMAL_PASS_CASE_RETICLE, test_thermal_reticle },
        { TEST_FPS_THERMAL_PASS_CASE_TARGET, test_thermal_target }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_THERMAL_PASS_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
