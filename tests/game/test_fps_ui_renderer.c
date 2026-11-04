#include "game/test_fps_ui_renderer.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_renderer.h"
#include "game/test_fps_ui_renderer_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

static void init_mock_font(AssetFontAtlas *font, GlyphMetric *metrics)
{
    for (uint32_t i = 0U; i < TEST_FPS_UI_GLYPH_COUNT; ++i) {
        metrics[i] = (GlyphMetric){
            .codepoint = i,
            .uv_min_x = 0.0f, .uv_min_y = 0.0f,
            .uv_max_x = 0.5f, .uv_max_y = 0.5f,
            .width = TEST_FPS_UI_GLYPH_W,
            .height = TEST_FPS_UI_GLYPH_H,
            .bearing_x = 1.0f,
            .bearing_y = TEST_FPS_UI_GLYPH_H,
            .advance_x = TEST_FPS_UI_GLYPH_ADV
        };
    }
    font->atlas_width = TEST_FPS_UI_ATLAS_DIM;
    font->atlas_height = TEST_FPS_UI_ATLAS_DIM;
    font->font_size = TEST_FPS_UI_FONT_SIZE;
    font->glyph_count = TEST_FPS_UI_GLYPH_COUNT;
    font->glyphs = metrics;
    font->atlas_pixels = NULL;
    font->atlas_pixel_bytes = 0U;
}

static void setup_mock_gpu_objects(
    TestCaseContext *ctx, Allocator *alloc, MockRhiDevice *mock_dev, RhiDevice *dev,
    RhiPipelineHandle *pipe, RhiSamplerHandle *sampler, RhiTextureHandle *white, RhiTextureHandle *target)
{
    TEST_CHECK_OK(ctx, mock_rhi_device_init(mock_dev, alloc));
    mock_rhi_device_get_rhi_device(mock_dev, dev);

    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(dev, &pd, pipe));

    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(dev, &sd, sampler));

    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FPS_UI_TEX_DIM, .height = TEST_FPS_UI_TEX_DIM,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(dev, &td, white));
    TEST_CHECK_OK(ctx, rhi_device_create_texture(dev, &td, target));
}

static void test_fps_ui_init_cleanup(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle white = {0}, target = {0};
    setup_mock_gpu_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &white, &target);

    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_FPS_UI_GLYPH_COUNT];
    init_mock_font(&font, metrics);

    FpsUiRendererDesc desc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .font_regular = &font, .font_bold = &font,
        .font_texture_regular = white, .font_texture_bold = white,
        .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));
    TEST_CHECK_TRUE(ctx, r.is_initialized);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_FALSE(ctx, r.is_initialized);

    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, target));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_fps_ui_nominal_hud(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle white = {0}, target = {0};
    setup_mock_gpu_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &white, &target);

    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_FPS_UI_GLYPH_COUNT];
    init_mock_font(&font, metrics);

    FpsUiRendererDesc desc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .font_regular = &font, .font_bold = &font,
        .font_texture_regular = white, .font_texture_bold = white,
        .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.health = 100U;
    snapshot.player.max_health = 100U;
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.slots[FPS_WEAPON_AK47].current_mag = 30U;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reserve_ammo = 90U;

    snapshot.weapons.slots[FPS_WEAPON_AK47].is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.has_magazine = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.stage_duration = 2.0f;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.timer = 1.0f;

    FpsHudModel hud_model = {0};
    hud_model.crosshair_hit_marker = true;
    hud_model.tooltip.is_visible = true;
    hud_model.tooltip.is_available = false;
    memcpy(hud_model.tooltip.key_label, "[E]", 4U);
    memcpy(hud_model.tooltip.action_label, "Open Door", 10U);
    hud_model.enemy_bar_count = 1U;
    hud_model.enemy_bars[0].is_visible = true;
    hud_model.enemy_bars[0].screen_x = 500.0f;
    hud_model.enemy_bars[0].screen_y = 300.0f;
    hud_model.enemy_bars[0].bar_width = 64.0f;
    hud_model.enemy_bars[0].bar_height = 6.0f;
    hud_model.enemy_bars[0].fill_width = 32.0f;
    hud_model.enemy_bars[0].trail_width = 48.0f;

    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&r, &snapshot, &hud_model));

    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_FPS_UI_CMD_CAP));
    TEST_CHECK_OK(ctx, fps_ui_renderer_record(&r, &cmd_list, target));

    TEST_CHECK_TRUE(ctx, fps_ui_renderer_get_draw_call_count(&r) > 0U);
    TEST_CHECK_TRUE(ctx, fps_ui_renderer_get_quad_count(&r) > 0U);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));

    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, target));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_fps_ui_resize(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle white = {0}, target = {0};
    setup_mock_gpu_objects(ctx, ctx->allocator, &mock_dev, &device, &pipe, &sampler, &white, &target);

    FpsUiRendererDesc desc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, ctx->allocator, &device, &desc));

    TEST_CHECK_OK(ctx, fps_ui_renderer_resize(&r, TEST_FPS_UI_RESIZE_W, TEST_FPS_UI_RESIZE_H));
    TEST_CHECK_FLOAT_NEAR(ctx, r.canvas_width, TEST_FPS_UI_RESIZE_W, TEST_FPS_UI_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, r.canvas_height, TEST_FPS_UI_RESIZE_H, TEST_FPS_UI_EPSILON);

    TEST_CHECK_RESULT(ctx, fps_ui_renderer_resize(&r, 0.0f, 100.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_resize(&r, 100.0f, -5.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, target));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static void test_fps_ui_null_guards(TestCaseContext *ctx)
{
    FpsUiRenderer r = {0};
    FpsRenderSnapshot s = {0};
    FpsHudModel m = {0};
    RhiCmdList cmd = {0};
    RhiTextureHandle target = { .slot_index = 1U, .generation = 1U };

    TEST_CHECK_RESULT(ctx, fps_ui_renderer_init(NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_resize(NULL, 100.0f, 100.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_prepare(NULL, &s, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_prepare(&r, NULL, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_record(NULL, &cmd, target), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_record(&r, NULL, target), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(ctx, fps_ui_renderer_get_draw_call_count(NULL), 0U);
    TEST_CHECK_U32_EQ(ctx, fps_ui_renderer_get_quad_count(NULL), 0U);
}

static EngineResult oom_step(Allocator *alloc, void *user_data)
{
    (void)user_data;
    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    EngineResult status = mock_rhi_device_init(&mock_dev, alloc);
    if (status != ENGINE_RESULT_OK) return status;
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    RhiPipelineHandle pipe = {0};
    status = rhi_device_create_pipeline(&device, &pd, &pipe);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(mock_rhi_device_cleanup(&mock_dev));
        return status;
    }

    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    RhiSamplerHandle sampler = {0};
    status = rhi_device_create_sampler(&device, &sd, &sampler);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(rhi_device_destroy_pipeline(&device, pipe));
        engine_result_ignore(mock_rhi_device_cleanup(&mock_dev));
        return status;
    }

    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_FPS_UI_TEX_DIM, .height = TEST_FPS_UI_TEX_DIM,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle white = {0};
    status = rhi_device_create_texture(&device, &td, &white);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(rhi_device_destroy_sampler(&device, sampler));
        engine_result_ignore(rhi_device_destroy_pipeline(&device, pipe));
        engine_result_ignore(mock_rhi_device_cleanup(&mock_dev));
        return status;
    }

    FpsUiRendererDesc desc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H
    };
    FpsUiRenderer r = {0};
    status = fps_ui_renderer_init(&r, alloc, &device, &desc);
    if (status == ENGINE_RESULT_OK) {
        engine_result_ignore(fps_ui_renderer_cleanup(&r));
    }
    engine_result_ignore(rhi_device_destroy_texture(&device, white));
    engine_result_ignore(rhi_device_destroy_sampler(&device, sampler));
    engine_result_ignore(rhi_device_destroy_pipeline(&device, pipe));
    engine_result_ignore(mock_rhi_device_cleanup(&mock_dev));
    return status;
}

static void test_fps_ui_oom(TestCaseContext *ctx)
{
    fixture_memory_run_oom_sweep(ctx, oom_step, NULL, TEST_FPS_UI_OOM_LIMIT);
}

static const TestCaseDesc FPS_UI_RENDERER_CASES[] = {
    { TEST_FPS_UI_CASE_INIT, test_fps_ui_init_cleanup },
    { TEST_FPS_UI_CASE_NOMINAL, test_fps_ui_nominal_hud },
    { TEST_FPS_UI_CASE_RESIZE, test_fps_ui_resize },
    { TEST_FPS_UI_CASE_NULL, test_fps_ui_null_guards },
    { TEST_FPS_UI_CASE_OOM, test_fps_ui_oom }
};

void test_fps_ui_renderer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_RENDERER_SUITE,
        .cases = FPS_UI_RENDERER_CASES,
        .case_count = sizeof(FPS_UI_RENDERER_CASES) / sizeof(FPS_UI_RENDERER_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
