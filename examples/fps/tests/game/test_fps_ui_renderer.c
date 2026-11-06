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
            .codepoint = i, .uv_min_x = 0.0f, .uv_min_y = 0.0f, .uv_max_x = 0.5f, .uv_max_y = 0.5f,
            .width = TEST_FPS_UI_GLYPH_W, .height = TEST_FPS_UI_GLYPH_H,
            .bearing_x = 1.0f, .bearing_y = TEST_FPS_UI_GLYPH_H, .advance_x = TEST_FPS_UI_GLYPH_ADV
        };
    }
    font->atlas_width = TEST_FPS_UI_ATLAS_DIM;
    font->atlas_height = TEST_FPS_UI_ATLAS_DIM;
    font->font_size = TEST_FPS_UI_FONT_SIZE;
    font->glyph_count = TEST_FPS_UI_GLYPH_COUNT;
    font->glyphs = metrics;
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
    if (target != NULL) TEST_CHECK_OK(ctx, rhi_device_create_texture(dev, &td, target));
}

static void cleanup_mock_gpu_objects(
    TestCaseContext *ctx, RhiDevice *dev, MockRhiDevice *mock_dev,
    RhiPipelineHandle pipe, RhiSamplerHandle sampler, RhiTextureHandle white, RhiTextureHandle target)
{
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(dev, white));
    if (rhi_texture_handle_is_valid(target)) TEST_CHECK_OK(ctx, rhi_device_destroy_texture(dev, target));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(dev, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(dev, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(mock_dev));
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
    FpsUiRendererDesc desc = { .pipeline = pipe, .sampler = sampler, .white_texture = white, .font_regular = &font, .font_bold = &font, .font_texture_regular = white, .font_texture_bold = white, .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));
    TEST_CHECK_TRUE(ctx, r.is_initialized);
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_FALSE(ctx, r.is_initialized);
    cleanup_mock_gpu_objects(ctx, &device, &mock_dev, pipe, sampler, white, target);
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
    FpsUiRendererDesc desc = { .pipeline = pipe, .sampler = sampler, .white_texture = white, .font_regular = &font, .font_bold = &font, .font_texture_regular = white, .font_texture_bold = white, .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.health = 100U;
    snapshot.player.max_health = 100U;
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.slots[FPS_WEAPON_AK47].current_mag = 30U;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reserve_ammo = 90U;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.has_magazine = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.is_reloading = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.has_magazine = true;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.stage_duration = 2.0f;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.elapsed = 1.0f;

    FpsHudModel hud_model = { .crosshair_hit_marker = true };
    hud_model.tooltip.is_visible = true;
    memcpy(hud_model.tooltip.key_label, "[E]", 4U);
    memcpy(hud_model.tooltip.action_label, "Open Door", 10U);
    hud_model.enemy_bar_count = 1U;
    hud_model.enemy_bars[0] = (FpsHudEnemyBar){ .is_visible = true, .screen_x = 500.0f, .screen_y = 300.0f, .bar_width = 64.0f, .bar_height = 6.0f, .fill_width = 32.0f, .trail_width = 48.0f };

    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&r, &snapshot, &hud_model, 0.016f));
    uint32_t text_widget_count = 0U;
    for (uint32_t i = 0U; i < r.tree.widget_count; ++i) {
        if (r.tree.widgets[i].type == UI_WIDGET_TYPE_TEXT) {
            text_widget_count++;
            TEST_CHECK_NOT_NULL(ctx, r.tree.widgets[i].font);
            TEST_CHECK_TRUE(ctx, rhi_texture_handle_is_valid(r.tree.widgets[i].texture));
            TEST_CHECK_TRUE(ctx, r.tree.widgets[i].shaped.quad_count > 0U);
        }
    }
    TEST_CHECK_TRUE(ctx, text_widget_count >= 3U);
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_FPS_UI_CMD_CAP));
    TEST_CHECK_OK(ctx, fps_ui_renderer_record(&r, &cmd_list, target));
    TEST_CHECK_TRUE(ctx, fps_ui_renderer_get_draw_call_count(&r) > 0U);
    TEST_CHECK_TRUE(ctx, fps_ui_renderer_get_quad_count(&r) > 0U);
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    cleanup_mock_gpu_objects(ctx, &device, &mock_dev, pipe, sampler, white, target);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_fps_ui_resize(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle white = {0};
    setup_mock_gpu_objects(ctx, ctx->allocator, &mock_dev, &device, &pipe, &sampler, &white, NULL);
    FpsUiRendererDesc desc = { .pipeline = pipe, .sampler = sampler, .white_texture = white, .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, ctx->allocator, &device, &desc));
    TEST_CHECK_OK(ctx, fps_ui_renderer_resize(&r, TEST_FPS_UI_RESIZE_W, TEST_FPS_UI_RESIZE_H));
    TEST_CHECK_FLOAT_NEAR(ctx, r.canvas_width, TEST_FPS_UI_RESIZE_W, TEST_FPS_UI_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, r.canvas_height, TEST_FPS_UI_RESIZE_H, TEST_FPS_UI_EPSILON);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_resize(&r, 0.0f, 100.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_resize(&r, 100.0f, -5.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    cleanup_mock_gpu_objects(ctx, &device, &mock_dev, pipe, sampler, white, RHI_TEXTURE_HANDLE_INVALID);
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
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_prepare(NULL, &s, &m, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_prepare(&r, NULL, &m, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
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
    if (mock_rhi_device_init(&mock_dev, alloc) != ENGINE_RESULT_OK) return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    mock_rhi_device_get_rhi_device(&mock_dev, &device);
    RhiGraphicsPipelineDesc pd = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    RhiPipelineHandle pipe = {0};
    EngineResult status = rhi_device_create_pipeline(&device, &pd, &pipe);
    RhiSamplerDesc sd = { .min_filter = RHI_FILTER_MODE_LINEAR, .mag_filter = RHI_FILTER_MODE_LINEAR };
    RhiSamplerHandle sampler = {0};
    if (status == ENGINE_RESULT_OK) status = rhi_device_create_sampler(&device, &sd, &sampler);
    RhiTextureDesc td = { .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM, .width = TEST_FPS_UI_TEX_DIM, .height = TEST_FPS_UI_TEX_DIM, .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_SAMPLING };
    RhiTextureHandle white = {0};
    if (status == ENGINE_RESULT_OK) status = rhi_device_create_texture(&device, &td, &white);
    FpsUiRendererDesc desc = { .pipeline = pipe, .sampler = sampler, .white_texture = white, .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H };
    FpsUiRenderer r = {0};
    if (status == ENGINE_RESULT_OK) {
        status = fps_ui_renderer_init(&r, alloc, &device, &desc);
        if (status == ENGINE_RESULT_OK) engine_result_ignore(fps_ui_renderer_cleanup(&r));
    }
    if (rhi_texture_handle_is_valid(white)) engine_result_ignore(rhi_device_destroy_texture(&device, white));
    if (rhi_sampler_handle_is_valid(sampler)) engine_result_ignore(rhi_device_destroy_sampler(&device, sampler));
    if (rhi_pipeline_handle_is_valid(pipe)) engine_result_ignore(rhi_device_destroy_pipeline(&device, pipe));
    engine_result_ignore(mock_rhi_device_cleanup(&mock_dev));
    return status;
}

static void test_fps_ui_oom(TestCaseContext *ctx)
{
    fixture_memory_run_oom_sweep(ctx, oom_step, NULL, TEST_FPS_UI_OOM_LIMIT);
}

static void test_fps_ui_zero_heap(TestCaseContext *ctx)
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
        .pipeline = pipe, .sampler = sampler, .white_texture = white, .font_regular = &font, .font_bold = &font,
        .font_texture_regular = white, .font_texture_bold = white, .canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.health = 100U;
    snapshot.player.max_health = 100U;
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.slots[FPS_WEAPON_AK47].current_mag = 30U;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reserve_ammo = 90U;
    snapshot.weapons.slots[FPS_WEAPON_AK47].reload.has_magazine = true;
    FpsHudModel hud_model = { .crosshair_hit_marker = true };
    hud_model.tooltip.is_visible = true;
    memcpy(hud_model.tooltip.key_label, "[E]", 4U);
    memcpy(hud_model.tooltip.action_label, "Open Door", 10U);

    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_FPS_UI_CMD_CAP));
    rhi_cmd_list_reset(&cmd_list);
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&r, &snapshot, &hud_model, TEST_FPS_UI_FROZEN_DELTA));
    TEST_CHECK_OK(ctx, fps_ui_renderer_record(&r, &cmd_list, target));
    TEST_CHECK_TRUE(ctx, fps_ui_renderer_get_reshape_count(&r) > TEST_FPS_UI_U32_ZERO);
    TEST_CHECK_TRUE(ctx, fps_ui_renderer_get_uploaded_bytes(&r) > TEST_FPS_UI_U32_ZERO);

    uint64_t alloc_calls_before = tracking_allocator_total_alloc_calls(&tracker);
    for (uint32_t f = 0U; f < TEST_FPS_UI_FRAME_COUNT; ++f) {
        rhi_cmd_list_reset(&cmd_list);
        TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&r, &snapshot, &hud_model, TEST_FPS_UI_FROZEN_DELTA));
        TEST_CHECK_U32_EQ(ctx, fps_ui_renderer_get_reshape_count(&r), TEST_FPS_UI_U32_ZERO);
        TEST_CHECK_OK(ctx, fps_ui_renderer_record(&r, &cmd_list, target));
    }
    snapshot.weapons.slots[FPS_WEAPON_AK47].current_mag = TEST_FPS_UI_MAG_NEXT;
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&r, &snapshot, &hud_model, TEST_FPS_UI_FROZEN_DELTA));
    TEST_CHECK_U32_EQ(ctx, fps_ui_renderer_get_reshape_count(&r), TEST_FPS_UI_U32_TWO);
    TEST_CHECK_OK(ctx, fps_ui_renderer_prepare(&r, &snapshot, &hud_model, TEST_FPS_UI_FROZEN_DELTA));
    TEST_CHECK_U32_EQ(ctx, fps_ui_renderer_get_reshape_count(&r), TEST_FPS_UI_U32_ZERO);
    uint64_t alloc_calls_after = tracking_allocator_total_alloc_calls(&tracker);
    TEST_CHECK_U64_EQ(ctx, alloc_calls_after, alloc_calls_before);

    uint32_t saved_qcap = r.tree.text_quads_capacity;
    r.tree.text_quads_capacity = TEST_FPS_UI_TINY_QUAD_CAP;
    TEST_CHECK_RESULT(ctx, fps_ui_renderer_prepare(&r, &snapshot, &hud_model, TEST_FPS_UI_FROZEN_DELTA), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    r.tree.text_quads_capacity = saved_qcap;

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    cleanup_mock_gpu_objects(ctx, &device, &mock_dev, pipe, sampler, white, target);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc FPS_UI_RENDERER_CASES[] = {
    { TEST_FPS_UI_CASE_INIT, test_fps_ui_init_cleanup },
    { TEST_FPS_UI_CASE_NOMINAL, test_fps_ui_nominal_hud },
    { TEST_FPS_UI_CASE_RESIZE, test_fps_ui_resize },
    { TEST_FPS_UI_CASE_NULL, test_fps_ui_null_guards },
    { TEST_FPS_UI_CASE_OOM, test_fps_ui_oom },
    { TEST_FPS_UI_CASE_ZERO_HEAP, test_fps_ui_zero_heap }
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
