#include "game/test_fps_ui_hud_widgets.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hud_texts.h"
#include "game/fps_ui_hud_widgets.h"
#include "game/fps_ui_renderer.h"
#include "game/test_fps_ui_hud_widgets_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

static void init_mock_font(AssetFontAtlas *font, GlyphMetric *metrics)
{
    for (uint32_t i = 0U; i < TEST_HUD_WIDGETS_GLYPH_COUNT; ++i) {
        metrics[i] = (GlyphMetric){
            .codepoint = i, .uv_min_x = 0.0f, .uv_min_y = 0.0f, .uv_max_x = 0.5f, .uv_max_y = 0.5f,
            .width = TEST_HUD_WIDGETS_GLYPH_W, .height = TEST_HUD_WIDGETS_GLYPH_H,
            .bearing_x = 1.0f, .bearing_y = TEST_HUD_WIDGETS_GLYPH_H, .advance_x = TEST_HUD_WIDGETS_GLYPH_ADV
        };
    }
    font->atlas_width = TEST_HUD_WIDGETS_ATLAS_DIM;
    font->atlas_height = TEST_HUD_WIDGETS_ATLAS_DIM;
    font->font_size = TEST_HUD_WIDGETS_FONT_SIZE;
    font->glyph_count = TEST_HUD_WIDGETS_GLYPH_COUNT;
    font->glyphs = metrics;
    font->atlas_pixels = NULL;
    font->atlas_pixel_bytes = 0U;
}

static void test_hud_widgets_null(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_ui_hud_widgets_build_crosshair(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_hud_widgets_build_player(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_hud_widgets_build_weapon(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_hud_widgets_build_tooltip(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_hud_widgets_build_enemy_bars(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_hud_widgets_build_header(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_hud_widgets_build(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    RhiPipelineHandle pipe = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pd, &pipe));
    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    RhiSamplerHandle sampler = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&device, &sd, &sampler));
    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_HUD_WIDGETS_TEX_DIM, .height = TEST_HUD_WIDGETS_TEX_DIM,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    RhiTextureHandle white = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &white));

    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_HUD_WIDGETS_GLYPH_COUNT];
    init_mock_font(&font, metrics);

    FpsUiRendererDesc desc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .font_regular = &font, .font_bold = &font,
        .font_texture_regular = white, .font_texture_bold = white,
        .canvas_width = TEST_HUD_WIDGETS_SCREEN_W, .canvas_height = TEST_HUD_WIDGETS_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.health = TEST_HUD_WIDGETS_HP;
    snapshot.player.max_health = TEST_HUD_WIDGETS_MAX_HP;
    snapshot.player.noise_radius = TEST_HUD_WIDGETS_NOISE;
    snapshot.score = TEST_HUD_WIDGETS_SCORE;
    snapshot.kill_count = TEST_HUD_WIDGETS_KILLS;
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.slots[FPS_WEAPON_AK47].current_mag = TEST_HUD_WIDGETS_MAG;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reserve_ammo = TEST_HUD_WIDGETS_RESERVE;
    snapshot.weapons.slots[FPS_WEAPON_AK47].is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.has_magazine = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.stage_duration = TEST_HUD_WIDGETS_DUR;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.elapsed = TEST_HUD_WIDGETS_ELAPSED;

    FpsHudModel hud_model = {0};
    hud_model.crosshair_hit_marker = true;
    hud_model.tooltip.is_visible = true;
    hud_model.tooltip.is_available = true;
    memcpy(hud_model.tooltip.key_label, TEST_HUD_WIDGETS_KEY, strlen(TEST_HUD_WIDGETS_KEY) + 1U);
    memcpy(hud_model.tooltip.action_label, TEST_HUD_WIDGETS_ACT, strlen(TEST_HUD_WIDGETS_ACT) + 1U);
    hud_model.enemy_bar_count = 1U;
    hud_model.enemy_bars[0].is_visible = true;
    hud_model.enemy_bars[0].screen_x = TEST_HUD_WIDGETS_ENEMY_X;
    hud_model.enemy_bars[0].screen_y = TEST_HUD_WIDGETS_ENEMY_Y;
    hud_model.enemy_bars[0].bar_width = TEST_HUD_WIDGETS_ENEMY_BW;
    hud_model.enemy_bars[0].bar_height = TEST_HUD_WIDGETS_ENEMY_BH;
    hud_model.enemy_bars[0].fill_width = TEST_HUD_WIDGETS_ENEMY_FW;
    hud_model.enemy_bars[0].trail_width = TEST_HUD_WIDGETS_ENEMY_TW;

    FpsUiHudWidgetsContext hctx = {
        .renderer = &r,
        .snapshot = &snapshot,
        .hud_model = &hud_model,
        .texts = NULL,
        .delta_time = 0.016f
    };

    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_crosshair(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_player(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_weapon(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_tooltip(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_enemy_bars(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_header(&hctx));

    TEST_CHECK_TRUE(ctx, r.tree.widget_count > 0U);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc FPS_UI_HUD_WIDGETS_CASES[] = {
    { TEST_FPS_UI_HUD_WIDGETS_CASE_NULL, test_hud_widgets_null },
    { TEST_FPS_UI_HUD_WIDGETS_CASE_BUILD, test_hud_widgets_build }
};

void test_fps_ui_hud_widgets_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_HUD_WIDGETS_SUITE,
        .cases = FPS_UI_HUD_WIDGETS_CASES,
        .case_count = sizeof(FPS_UI_HUD_WIDGETS_CASES) / sizeof(FPS_UI_HUD_WIDGETS_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
