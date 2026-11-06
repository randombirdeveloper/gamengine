#include "game/test_fps_scope_reticle.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_scope_reticle.h"
#include "game/test_fps_scope_reticle_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

static void test_reticle_invalid(TestCaseContext *ctx)
{
    FpsScopeReticleDesc desc = {
        .lens_rect = { TEST_FPS_SCOPE_RETICLE_LENS_X, TEST_FPS_SCOPE_RETICLE_LENS_Y, TEST_FPS_SCOPE_RETICLE_LENS_DIM, TEST_FPS_SCOPE_RETICLE_LENS_DIM },
        .alpha = TEST_FPS_SCOPE_RETICLE_ALPHA,
        .illuminated = false
    };

    TEST_CHECK_RESULT(ctx, fps_scope_reticle_draw(NULL, &desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_scope_reticle_draw((FpsUiRenderer *)1, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsScopeReticleDesc bad_dim = desc;
    bad_dim.lens_rect.width = 0.0f;
    TEST_CHECK_RESULT(ctx, fps_scope_reticle_draw((FpsUiRenderer *)1, &bad_dim), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsScopeReticleDesc bad_alpha = desc;
    bad_alpha.alpha = 0.0f;
    TEST_CHECK_RESULT(ctx, fps_scope_reticle_draw((FpsUiRenderer *)1, &bad_alpha), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_reticle_draw(TestCaseContext *ctx)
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
        .width = 16U, .height = 16U,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &white));

    FpsUiRendererDesc rdesc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_SCOPE_RETICLE_SCREEN_W, .canvas_height = TEST_FPS_SCOPE_RETICLE_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &rdesc));

    FpsScopeReticleDesc desc = {
        .lens_rect = { TEST_FPS_SCOPE_RETICLE_LENS_X, TEST_FPS_SCOPE_RETICLE_LENS_Y, TEST_FPS_SCOPE_RETICLE_LENS_DIM, TEST_FPS_SCOPE_RETICLE_LENS_DIM },
        .alpha = TEST_FPS_SCOPE_RETICLE_ALPHA,
        .illuminated = false
    };

    uint32_t count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_scope_reticle_draw(&r, &desc));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_reticle_illuminated(TestCaseContext *ctx)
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
        .width = 16U, .height = 16U,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &white));

    FpsUiRendererDesc rdesc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_SCOPE_RETICLE_SCREEN_W, .canvas_height = TEST_FPS_SCOPE_RETICLE_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &rdesc));

    FpsScopeReticleDesc desc = {
        .lens_rect = { TEST_FPS_SCOPE_RETICLE_LENS_X, TEST_FPS_SCOPE_RETICLE_LENS_Y, TEST_FPS_SCOPE_RETICLE_LENS_DIM, TEST_FPS_SCOPE_RETICLE_LENS_DIM },
        .alpha = 0.85f,
        .illuminated = true
    };

    uint32_t count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_scope_reticle_draw(&r, &desc));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

void test_fps_scope_reticle_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SCOPE_RETICLE_CASE_INVALID, test_reticle_invalid },
        { TEST_FPS_SCOPE_RETICLE_CASE_DRAW, test_reticle_draw },
        { TEST_FPS_SCOPE_RETICLE_CASE_ILLUMINATED, test_reticle_illuminated }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_SCOPE_RETICLE_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
