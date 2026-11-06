#include "game/test_fps_ui_hud_widgets.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hud_texts.h"
#include "game/fps_ui_hud_widgets.h"
#include "game/fps_ui_renderer.h"
#include "game/test_fps_ui_hud_widgets_defs.h"
#include "i18n/i18n_utf8.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

typedef struct TestHudRendererFixture {
    MockRhiDevice mock_dev;
    RhiDevice device;
    RhiPipelineHandle pipe;
    RhiSamplerHandle sampler;
    RhiTextureHandle white;
    AssetFontAtlas font;
    GlyphMetric metrics[TEST_HUD_WIDGETS_GLYPH_COUNT];
    FpsUiRenderer renderer;
} TestHudRendererFixture;

static void init_mock_font(AssetFontAtlas *font, GlyphMetric *metrics)
{
    static const uint32_t tr_cps[12] = {
        0x00C7U, 0x00E7U, 0x011EU, 0x011FU, 0x0130U, 0x0131U,
        0x00D6U, 0x00F6U, 0x015EU, 0x015FU, 0x00DCU, 0x00FCU
    };
    for (uint32_t i = 0U; i < TEST_HUD_WIDGETS_GLYPH_COUNT; ++i) {
        uint32_t cp = (i < 128U) ? i : tr_cps[i - 128U];
        metrics[i] = (GlyphMetric){
            .codepoint = cp, .uv_min_x = 0.0f, .uv_min_y = 0.0f, .uv_max_x = 0.5f, .uv_max_y = 0.5f,
            .width = TEST_HUD_WIDGETS_GLYPH_W, .height = TEST_HUD_WIDGETS_GLYPH_H,
            .bearing_x = 1.0f, .bearing_y = TEST_HUD_WIDGETS_GLYPH_H, .advance_x = TEST_HUD_WIDGETS_GLYPH_ADV
        };
    }
    font->atlas_width = TEST_HUD_WIDGETS_ATLAS_DIM;
    font->atlas_height = TEST_HUD_WIDGETS_ATLAS_DIM;
    font->font_size = TEST_HUD_WIDGETS_FONT_SIZE;
    font->glyph_count = TEST_HUD_WIDGETS_GLYPH_COUNT;
    font->glyphs = metrics;
}

static void setup_fixture(TestCaseContext *ctx, Allocator *alloc, TestHudRendererFixture *fx)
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
        .width = TEST_HUD_WIDGETS_TEX_DIM, .height = TEST_HUD_WIDGETS_TEX_DIM,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&fx->device, &td, &fx->white));
    init_mock_font(&fx->font, fx->metrics);
    FpsUiRendererDesc desc = {
        .pipeline = fx->pipe, .sampler = fx->sampler, .white_texture = fx->white,
        .font_regular = &fx->font, .font_bold = &fx->font,
        .font_texture_regular = fx->white, .font_texture_bold = fx->white,
        .canvas_width = TEST_HUD_WIDGETS_SCREEN_W, .canvas_height = TEST_HUD_WIDGETS_SCREEN_H
    };
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&fx->renderer, alloc, &fx->device, &desc));
}

static void teardown_fixture(TestCaseContext *ctx, TestHudRendererFixture *fx)
{
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&fx->renderer));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&fx->device, fx->white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&fx->device, fx->sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&fx->device, fx->pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&fx->mock_dev));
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
    TestHudRendererFixture fx = {0};
    setup_fixture(ctx, tracked, &fx);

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

    FpsHudModel hud_model = { .crosshair_hit_marker = true };
    hud_model.tooltip.is_visible = true;
    hud_model.tooltip.is_available = true;
    memcpy(hud_model.tooltip.key_label, TEST_HUD_WIDGETS_KEY, strlen(TEST_HUD_WIDGETS_KEY) + 1U);
    memcpy(hud_model.tooltip.action_label, TEST_HUD_WIDGETS_ACT, strlen(TEST_HUD_WIDGETS_ACT) + 1U);
    hud_model.enemy_bar_count = 1U;
    hud_model.enemy_bars[0] = (FpsHudEnemyBar){
        .is_visible = true, .screen_x = TEST_HUD_WIDGETS_ENEMY_X, .screen_y = TEST_HUD_WIDGETS_ENEMY_Y,
        .bar_width = TEST_HUD_WIDGETS_ENEMY_BW, .bar_height = TEST_HUD_WIDGETS_ENEMY_BH,
        .fill_width = TEST_HUD_WIDGETS_ENEMY_FW, .trail_width = TEST_HUD_WIDGETS_ENEMY_TW
    };

    FpsUiHudWidgetsContext hctx = { .renderer = &fx.renderer, .snapshot = &snapshot, .hud_model = &hud_model, .delta_time = 0.016f };
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_crosshair(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_player(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_weapon(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_tooltip(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_enemy_bars(&hctx));
    TEST_CHECK_OK(ctx, fps_ui_hud_widgets_build_header(&hctx));
    TEST_CHECK_TRUE(ctx, fx.renderer.tree.widget_count > 0U);

    teardown_fixture(ctx, &fx);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_hud_widgets_ink_matrix_and_utf8(TestCaseContext *ctx)
{
    TestHudRendererFixture fx = {0};
    setup_fixture(ctx, ctx->allocator, &fx);
    FpsUiRenderer *r = &fx.renderer;

    static const float widths[TEST_HUD_WIDGETS_RES_COUNT] = {
        TEST_HUD_WIDGETS_W_360P, TEST_HUD_WIDGETS_W_720P, TEST_HUD_WIDGETS_W_1080P, TEST_HUD_WIDGETS_W_1440P
    };
    static const float heights[TEST_HUD_WIDGETS_RES_COUNT] = {
        TEST_HUD_WIDGETS_H_360P, TEST_HUD_WIDGETS_H_720P, TEST_HUD_WIDGETS_H_1080P, TEST_HUD_WIDGETS_H_1440P
    };
    static const float scales[TEST_HUD_WIDGETS_SCALE_COUNT] = {
        TEST_HUD_WIDGETS_SCALE_100, TEST_HUD_WIDGETS_SCALE_125, TEST_HUD_WIDGETS_SCALE_150
    };

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.health = TEST_HUD_WIDGETS_HP;
    snapshot.player.max_health = TEST_HUD_WIDGETS_MAX_HP;
    snapshot.player.noise_radius = TEST_HUD_WIDGETS_NOISE;
    snapshot.score = TEST_HUD_WIDGETS_SCORE;
    snapshot.kill_count = TEST_HUD_WIDGETS_KILLS;
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.slots[FPS_WEAPON_AK47].current_mag = TEST_HUD_WIDGETS_MAG;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reserve_ammo = TEST_HUD_WIDGETS_RESERVE;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.has_magazine = true;
    snapshot.tooltip.is_visible = true;
    snapshot.tooltip.is_available = false;
    memcpy(snapshot.tooltip.key_label, TEST_HUD_WIDGETS_KEY, strlen(TEST_HUD_WIDGETS_KEY) + 1U);
    memcpy(snapshot.tooltip.action_label, TEST_HUD_WIDGETS_TR_LONG_ACT, strlen(TEST_HUD_WIDGETS_TR_LONG_ACT) + 1U);
    FpsHudModel hud_model = { .tooltip = snapshot.tooltip };

    for (uint32_t res_i = 0U; res_i < TEST_HUD_WIDGETS_RES_COUNT; ++res_i) {
        for (uint32_t sc_i = 0U; sc_i < TEST_HUD_WIDGETS_SCALE_COUNT; ++sc_i) {
            r->menu.prefs.text_scale = scales[sc_i];
            r->theme.text_scale = scales[sc_i];
            TEST_CHECK_OK(ctx, fps_ui_renderer_resize(r, widths[res_i], heights[res_i]));
            snapshot.is_paused = false;
            TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, FPS_UI_FEEDBACK_FADE_IN_TIME));
            TEST_CHECK_OK(ctx, fps_ui_renderer_validate_ink_bounds(r));
            for (uint32_t w_i = 0U; w_i < r->tree.widget_count; ++w_i) {
                if (r->tree.widgets[w_i].type == UI_WIDGET_TYPE_TEXT) {
                    size_t cp_cnt = 0U;
                    TEST_CHECK_OK(ctx, i18n_utf8_count_codepoints(string_view_from_cstr(r->tree.widgets[w_i].direct_text), &cp_cnt));
                    TEST_CHECK_TRUE(ctx, cp_cnt > 0U);
                }
            }
            snapshot.is_paused = true;
            TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_60FPS));
            TEST_CHECK_OK(ctx, fps_ui_renderer_validate_ink_bounds(r));
            TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&r->menu, FPS_MENU_SCREEN_HELP));
            TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_60FPS));
            TEST_CHECK_U32_EQ(ctx, (uint32_t)r->menu.active_screen, (uint32_t)FPS_MENU_SCREEN_HELP);
            TEST_CHECK_OK(ctx, fps_ui_renderer_validate_ink_bounds(r));
        }
    }
    teardown_fixture(ctx, &fx);
}

static void test_hud_widgets_reload_and_clock(TestCaseContext *ctx)
{
    TestHudRendererFixture fx = {0};
    setup_fixture(ctx, ctx->allocator, &fx);
    FpsUiRenderer *r = &fx.renderer;

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.health = TEST_HUD_WIDGETS_HP;
    snapshot.player.max_health = TEST_HUD_WIDGETS_MAX_HP;
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.slots[FPS_WEAPON_AK47].is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.has_magazine = false;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.stage_duration = TEST_HUD_WIDGETS_DUR;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.elapsed = TEST_HUD_WIDGETS_ELAPSED;
    FpsHudModel hud_model = {0};

    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_60FPS));
    TEST_CHECK_OK(ctx, fps_ui_renderer_validate_ink_bounds(r));
    bool found_no_mag = false, found_reload = false;
    for (uint32_t i = 0U; i < r->tree.widget_count; ++i) {
        if (r->tree.widgets[i].type == UI_WIDGET_TYPE_TEXT && !r->tree.widgets[i].is_shadow) {
            if (strcmp(r->tree.widgets[i].direct_text, FPS_UI_TEXT_MAG_ABSENT) == 0) found_no_mag = true;
            if (strcmp(r->tree.widgets[i].direct_text, FPS_UI_TEXT_RELOADING) == 0) found_reload = true;
        }
    }
    TEST_CHECK_TRUE(ctx, found_no_mag);
    TEST_CHECK_TRUE(ctx, found_reload);

    snapshot.weapons.active_slot = FPS_WEAPON_SHOTGUN;
    FpsWeaponSlot *sg = &snapshot.weapons.slots[FPS_WEAPON_SHOTGUN];
    sg->is_reloading = true;
    sg->reload.is_reloading = true;
    sg->reload.has_magazine = true;
    sg->reload.reload_type = FPS_RELOAD_TYPE_SHOTGUN_TUBE;
    sg->reload.shells_to_insert = TEST_HUD_WIDGETS_SHELL_COUNT;
    sg->reload.timeline.stages[FPS_RELOAD_STAGE_LOWER] = TEST_HUD_WIDGETS_STAGE_LOWER_T;
    sg->reload.timeline.stages[FPS_RELOAD_STAGE_INSERT] = TEST_HUD_WIDGETS_STAGE_INSERT_T;
    sg->reload.timeline.stages[FPS_RELOAD_STAGE_READY] = TEST_HUD_WIDGETS_STAGE_READY_T;
    float prev_bar_w = TEST_HUD_WIDGETS_F32_ZERO;
    for (uint32_t sh = TEST_HUD_WIDGETS_U32_ZERO; sh < TEST_HUD_WIDGETS_SHELL_COUNT; ++sh) {
        sg->reload.shells_inserted = sh;
        sg->reload.elapsed = TEST_HUD_WIDGETS_STAGE_LOWER_T + (((float)sh + TEST_HUD_WIDGETS_F32_HALF) * TEST_HUD_WIDGETS_STAGE_INSERT_T);
        TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_60FPS));
        float cur_bar_w = TEST_HUD_WIDGETS_F32_ZERO;
        for (uint32_t index = INDEX_FIRST; index < r->tree.widget_count; index += INDEX_STEP) {
            const UiWidget *widget = &r->tree.widgets[index];
            if (widget->type == UI_WIDGET_TYPE_PANEL && widget->color.x == r->theme.palette.accent.x &&
                widget->computed_rect.height == FPS_UI_RELOAD_BAR_H * r->layout.scale) {
                cur_bar_w = widget->computed_rect.width;
            }
        }
        TEST_CHECK_TRUE(ctx, cur_bar_w > prev_bar_w);
        prev_bar_w = cur_bar_w;
    }

    snapshot.tooltip.is_visible = true;
    hud_model.tooltip.is_visible = true;
    r->feedback.tooltip_alpha = TEST_HUD_WIDGETS_F32_ZERO;
    fps_ui_renderer_set_frame_clock(r, TEST_HUD_WIDGETS_FRAME_10, TEST_HUD_WIDGETS_DT_144FPS);
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_30FPS));
    float alpha_after_first = r->feedback.tooltip_alpha;
    TEST_CHECK_TRUE(ctx, alpha_after_first > TEST_HUD_WIDGETS_F32_ZERO);
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_30FPS));
    TEST_CHECK_FLOAT_NEAR(ctx, r->feedback.tooltip_alpha, alpha_after_first, TEST_HUD_WIDGETS_EPSILON);
    fps_ui_renderer_set_frame_clock(r, TEST_HUD_WIDGETS_FRAME_11, TEST_HUD_WIDGETS_DT_240FPS);
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_30FPS));
    TEST_CHECK_TRUE(ctx, r->feedback.tooltip_alpha > alpha_after_first);

    static const uint32_t fps_rates[TEST_HUD_WIDGETS_RATE_COUNT] = {
        TEST_HUD_WIDGETS_FPS_30, TEST_HUD_WIDGETS_FPS_60, TEST_HUD_WIDGETS_FPS_144, TEST_HUD_WIDGETS_FPS_240
    };
    uint64_t fid = TEST_HUD_WIDGETS_FRAME_BASE;
    for (uint32_t ri = TEST_HUD_WIDGETS_U32_ZERO; ri < TEST_HUD_WIDGETS_RATE_COUNT; ++ri) {
        r->feedback.hit_marker_timer = TEST_HUD_WIDGETS_F32_HALF;
        float dt = TEST_HUD_WIDGETS_F32_HALF / (float)fps_rates[ri];
        for (uint32_t f = TEST_HUD_WIDGETS_U32_ZERO; f < fps_rates[ri]; ++f) {
            fps_ui_renderer_set_frame_clock(r, ++fid, dt);
            TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(r, &snapshot, &hud_model, TEST_HUD_WIDGETS_DT_30FPS));
        }
        TEST_CHECK_FLOAT_NEAR(ctx, r->feedback.hit_marker_timer, TEST_HUD_WIDGETS_F32_ZERO, TEST_HUD_WIDGETS_EPSILON);
    }

    teardown_fixture(ctx, &fx);
}

static const TestCaseDesc FPS_UI_HUD_WIDGETS_CASES[] = {
    { TEST_FPS_UI_HUD_WIDGETS_CASE_NULL, test_hud_widgets_null },
    { TEST_FPS_UI_HUD_WIDGETS_CASE_BUILD, test_hud_widgets_build },
    { TEST_FPS_UI_HUD_WIDGETS_CASE_MATRIX, test_hud_widgets_ink_matrix_and_utf8 },
    { TEST_FPS_UI_HUD_WIDGETS_CASE_RELOAD, test_hud_widgets_reload_and_clock }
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
