#include "game/test_fps_weapon_thumbnails.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_weapon_thumbnails.h"
#include "game/test_fps_weapon_thumbnails_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

typedef struct TestThumbFixture {
    MockRhiDevice mock_dev;
    RhiDevice device;
    RhiPipelineHandle pipe;
    RhiSamplerHandle sampler;
    RhiTextureHandle white;
    AssetFontAtlas font;
    GlyphMetric metrics[128];
    FpsUiRenderer renderer;
} TestThumbFixture;

static void init_font(AssetFontAtlas *font, GlyphMetric *metrics)
{
    for (uint32_t i = 0U; i < 128U; ++i) {
        metrics[i] = (GlyphMetric){
            .codepoint = i, .uv_min_x = 0.0f, .uv_min_y = 0.0f, .uv_max_x = 0.5f, .uv_max_y = 0.5f,
            .width = 8.0f, .height = 12.0f, .bearing_x = 0.0f, .bearing_y = 12.0f, .advance_x = 8.0f
        };
    }
    font->atlas_width = 128.0f;
    font->atlas_height = 128.0f;
    font->font_size = 12.0f;
    font->glyph_count = 128U;
    font->glyphs = metrics;
}

static void setup_thumb(TestCaseContext *ctx, Allocator *alloc, TestThumbFixture *fx)
{
    memset(fx, 0, sizeof(*fx));
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&fx->mock_dev, alloc));
    mock_rhi_device_get_rhi_device(&fx->mock_dev, &fx->device);
    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&fx->device, &pd, &fx->pipe));
    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&fx->device, &sd, &fx->sampler));
    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = 64U, .height = 64U, .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&fx->device, &td, &fx->white));
    init_font(&fx->font, fx->metrics);
    FpsUiRendererDesc desc = {
        .pipeline = fx->pipe, .sampler = fx->sampler, .white_texture = fx->white,
        .font_regular = &fx->font, .font_bold = &fx->font,
        .font_texture_regular = fx->white, .font_texture_bold = fx->white,
        .canvas_width = TEST_FPS_THUMB_CANVAS_W, .canvas_height = TEST_FPS_THUMB_CANVAS_H
    };
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&fx->renderer, alloc, &fx->device, &desc));
}

static void teardown_thumb(TestCaseContext *ctx, TestThumbFixture *fx)
{
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&fx->renderer));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&fx->device, fx->white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&fx->device, fx->sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&fx->device, fx->pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&fx->mock_dev));
}

static void test_thumbnails_invalid(TestCaseContext *ctx)
{
    Vec4 col = { 1.0f, 1.0f, 1.0f, 1.0f };
    TEST_CHECK_RESULT(ctx, fps_weapon_thumbnail_draw(NULL, FPS_WEAPON_AK47, 0.0f, 0.0f, 1.0f, col, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_thumbnails_draw(TestCaseContext *ctx)
{
    TrackingAllocator tr;
    Allocator *ta = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tr, ctx->allocator, &ta));
    TestThumbFixture fx;
    setup_thumb(ctx, ta, &fx);

    Vec4 col = FPS_THUMB_COLOR_STEEL;
    for (uint32_t w = 0U; w < FPS_WEAPON_COUNT; ++w) {
        uint32_t before = fx.renderer.tree.widget_count;
        TEST_CHECK_OK(ctx, fps_weapon_thumbnail_draw(&fx.renderer, w, TEST_FPS_THUMB_POS_X, TEST_FPS_THUMB_POS_Y, TEST_FPS_THUMB_SCALE_NORMAL, col, true));
        TEST_CHECK_TRUE(ctx, fx.renderer.tree.widget_count > before);
    }
    TEST_CHECK_RESULT(ctx, fps_weapon_thumbnail_draw(&fx.renderer, 999U, 0.0f, 0.0f, 1.0f, col, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_weapon_thumbnail_draw(&fx.renderer, FPS_WEAPON_AK47, 0.0f, 0.0f, 0.0f, col, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    teardown_thumb(ctx, &fx);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tr), (size_t)0U);
}

static void test_thumbnails_active(TestCaseContext *ctx)
{
    TrackingAllocator tr;
    Allocator *ta = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tr, ctx->allocator, &ta));
    TestThumbFixture fx;
    setup_thumb(ctx, ta, &fx);

    Vec4 col = FPS_THUMB_COLOR_STEEL;
    uint32_t before = fx.renderer.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_weapon_thumbnail_draw(&fx.renderer, FPS_WEAPON_SNIPER, 50.0f, 50.0f, 1.0f, col, false));
    TEST_CHECK_TRUE(ctx, fx.renderer.tree.widget_count > before);

    teardown_thumb(ctx, &fx);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tr), (size_t)0U);
}

static const TestCaseDesc FPS_WEAPON_THUMBNAILS_CASES[] = {
    { TEST_FPS_WEAPON_THUMBNAILS_CASE_INVALID, test_thumbnails_invalid },
    { TEST_FPS_WEAPON_THUMBNAILS_CASE_DRAW, test_thumbnails_draw },
    { TEST_FPS_WEAPON_THUMBNAILS_CASE_ACTIVE, test_thumbnails_active }
};

void test_fps_weapon_thumbnails_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_WEAPON_THUMBNAILS_SUITE,
        .cases = FPS_WEAPON_THUMBNAILS_CASES,
        .case_count = sizeof(FPS_WEAPON_THUMBNAILS_CASES) / sizeof(FPS_WEAPON_THUMBNAILS_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
