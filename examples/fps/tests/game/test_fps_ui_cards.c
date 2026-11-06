#include "game/test_fps_ui_cards.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_cards.h"
#include "game/fps_ui_renderer.h"
#include "game/test_fps_ui_cards_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

typedef struct TestCardsFixture {
    MockRhiDevice mock_dev;
    RhiDevice device;
    RhiPipelineHandle pipe;
    RhiSamplerHandle sampler;
    RhiTextureHandle white;
    AssetFontAtlas font;
    GlyphMetric metrics[128];
    FpsUiRenderer renderer;
} TestCardsFixture;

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

static void setup_cards(TestCaseContext *ctx, Allocator *alloc, TestCardsFixture *fx)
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
        .canvas_width = TEST_FPS_UI_CARDS_CANVAS_W, .canvas_height = TEST_FPS_UI_CARDS_CANVAS_H
    };
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&fx->renderer, alloc, &fx->device, &desc));
}

static void teardown_cards(TestCaseContext *ctx, TestCardsFixture *fx)
{
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&fx->renderer));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&fx->device, fx->white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&fx->device, fx->sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&fx->device, fx->pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&fx->mock_dev));
}

static void test_cards_invalid(TestCaseContext *ctx)
{
    UiRect r = { 0.0f, 0.0f, 100.0f, 30.0f };
    Vec4 col = { 1.0f, 1.0f, 1.0f, 1.0f };
    TEST_CHECK_RESULT(ctx, fps_ui_cards_draw_icon(NULL, FPS_UI_ICON_SKULL, 0.0f, 0.0f, 16.0f, col), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_cards_draw_frame(NULL, r, col, col, col, 1.0f, 2.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_cards_draw_stat(NULL, r, FPS_UI_ICON_SKULL, string_view_from_cstr("T"), string_view_from_cstr("V"), col, NULL, RHI_TEXTURE_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_cards_build_header(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_cards_icons(TestCaseContext *ctx)
{
    TrackingAllocator tr;
    Allocator *ta = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tr, ctx->allocator, &ta));
    TestCardsFixture fx;
    setup_cards(ctx, ta, &fx);

    Vec4 col = FPS_UI_CARD_COLOR_ICON_BASE;
    for (uint32_t i = 0U; i < (uint32_t)FPS_UI_ICON_COUNT; ++i) {
        uint32_t before = fx.renderer.tree.widget_count;
        TEST_CHECK_OK(ctx, fps_ui_cards_draw_icon(&fx.renderer, (FpsUiIconType)i, 20.0f, 20.0f, 16.0f, col));
        TEST_CHECK_TRUE(ctx, fx.renderer.tree.widget_count > before);
    }
    TEST_CHECK_RESULT(ctx, fps_ui_cards_draw_icon(&fx.renderer, (FpsUiIconType)99U, 20.0f, 20.0f, 16.0f, col), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    teardown_cards(ctx, &fx);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tr), (size_t)0U);
}

static void test_cards_frame(TestCaseContext *ctx)
{
    TrackingAllocator tr;
    Allocator *ta = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tr, ctx->allocator, &ta));
    TestCardsFixture fx;
    setup_cards(ctx, ta, &fx);

    UiRect r = { 10.0f, 10.0f, 100.0f, 40.0f };
    uint32_t before = fx.renderer.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_ui_cards_draw_frame(&fx.renderer, r, FPS_UI_CARD_COLOR_BG, FPS_UI_CARD_COLOR_BORDER, FPS_UI_CARD_COLOR_ACCENT_KILLS, 1.0f, 3.0f));
    TEST_CHECK_TRUE(ctx, fx.renderer.tree.widget_count >= before + 2U);

    teardown_cards(ctx, &fx);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tr), (size_t)0U);
}

static void test_cards_stat(TestCaseContext *ctx)
{
    TrackingAllocator tr;
    Allocator *ta = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tr, ctx->allocator, &ta));
    TestCardsFixture fx;
    setup_cards(ctx, ta, &fx);

    UiRect r = { 10.0f, 10.0f, 120.0f, 40.0f };
    uint32_t before = fx.renderer.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_ui_cards_draw_stat(&fx.renderer, r, FPS_UI_ICON_STAR, string_view_from_cstr("SCORE"), string_view_from_cstr("1250"), FPS_UI_CARD_COLOR_ACCENT_SCORE, &fx.font, fx.white));
    TEST_CHECK_TRUE(ctx, fx.renderer.tree.widget_count > before);

    teardown_cards(ctx, &fx);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tr), (size_t)0U);
}

static void test_cards_header(TestCaseContext *ctx)
{
    TrackingAllocator tr;
    Allocator *ta = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tr, ctx->allocator, &ta));
    TestCardsFixture fx;
    setup_cards(ctx, ta, &fx);

    FpsRenderSnapshot snap = {0};
    snap.kill_count = 14U;
    snap.score = 2500U;
    snap.player.cash = 450U;
    fx.renderer.layout.header_rect = (UiRect){ 10.0f, 10.0f, 180.0f, 52.0f };

    FpsUiHudWidgetsContext hctx = {
        .renderer = &fx.renderer,
        .snapshot = &snap,
        .hud_model = NULL,
        .texts = NULL,
        .delta_time = 0.016f
    };
    uint32_t before = fx.renderer.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_ui_cards_build_header(&hctx));
    TEST_CHECK_TRUE(ctx, fx.renderer.tree.widget_count > before);

    teardown_cards(ctx, &fx);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tr), (size_t)0U);
}

static const TestCaseDesc FPS_UI_CARDS_CASES[] = {
    { TEST_FPS_UI_CARDS_CASE_INVALID, test_cards_invalid },
    { TEST_FPS_UI_CARDS_CASE_ICONS, test_cards_icons },
    { TEST_FPS_UI_CARDS_CASE_FRAME, test_cards_frame },
    { TEST_FPS_UI_CARDS_CASE_STAT, test_cards_stat },
    { TEST_FPS_UI_CARDS_CASE_HEADER, test_cards_header }
};

void test_fps_ui_cards_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_CARDS_SUITE,
        .cases = FPS_UI_CARDS_CASES,
        .case_count = sizeof(FPS_UI_CARDS_CASES) / sizeof(FPS_UI_CARDS_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
