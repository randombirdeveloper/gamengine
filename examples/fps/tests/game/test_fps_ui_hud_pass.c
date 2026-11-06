#include "game/test_fps_ui_hud_pass.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_hud_pass.h"
#include "game/fps_ui_renderer.h"
#include "game/test_fps_ui_hud_pass_defs.h"
#include "game/test_fps_ui_renderer_defs.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "memory/tracking_allocator.h"

static void test_hud_pass(TestCaseContext *ctx)
{
    FpsUiHudWidgetsContext context = CORE_ZERO_INIT;
    TEST_CHECK_RESULT(ctx, fps_ui_hud_pass_build(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_hud_pass_build(&context), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TrackingAllocator tracker = CORE_ZERO_INIT;
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
    MockRhiDevice mock = CORE_ZERO_INIT;
    RhiDevice device = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock, tracked));
    mock_rhi_device_get_rhi_device(&mock, &device);
    FpsUiRenderer renderer = CORE_ZERO_INIT;
    FpsUiRendererDesc descriptor = {.canvas_width = TEST_FPS_UI_SCREEN_W, .canvas_height = TEST_FPS_UI_SCREEN_H};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&renderer, tracked, &device, &descriptor));
    FpsRenderSnapshot snapshot = CORE_ZERO_INIT;
    FpsHudModel model = CORE_ZERO_INIT;
    context.renderer = &renderer;
    context.snapshot = &snapshot;
    TEST_CHECK_RESULT(ctx, fps_ui_hud_pass_build(&context), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    context.hud_model = &model;
    TEST_CHECK_OK(ctx, fps_ui_hud_pass_build(&context));
    TEST_CHECK_TRUE(ctx, renderer.tree.widget_count > U32_ZERO);
    GlyphMetric glyph = {.codepoint = TEST_HUD_PASS_CODEPOINT, .width = TEST_HUD_PASS_GLYPH_SIZE,
        .height = TEST_HUD_PASS_GLYPH_SIZE, .advance_x = TEST_HUD_PASS_GLYPH_SIZE};
    AssetFontAtlas font = {.font_size = TEST_HUD_PASS_GLYPH_SIZE, .glyph_count = U32_ONE, .glyphs = &glyph};
    renderer.font_regular = &font;
    context.delta_time = FPS_PERF_OVERLAY_UPDATE_INTERVAL;
    ui_widget_tree_begin_frame(&renderer.tree);
    TEST_CHECK_OK(ctx, fps_ui_hud_pass_build(&context));
    TEST_CHECK_OK(ctx, ui_widget_tree_update_layout(&renderer.tree, renderer.canvas_width, renderer.canvas_height));
    uint64_t allocations = tracking_allocator_total_alloc_calls(&tracker);
    context.delta_time = TEST_HUD_PASS_DELTA;
    for (uint32_t frame = U32_ZERO; frame < TEST_FPS_UI_FRAME_COUNT; frame += U32_ONE) {
        ui_widget_tree_begin_frame(&renderer.tree);
        TEST_CHECK_OK(ctx, fps_ui_hud_pass_build(&context));
        TEST_CHECK_OK(ctx, ui_widget_tree_update_layout(&renderer.tree, renderer.canvas_width, renderer.canvas_height));
    }
    TEST_CHECK_U64_EQ(ctx, tracking_allocator_total_alloc_calls(&tracker), allocations);
    TEST_CHECK_TRUE(ctx, renderer.performance.fps > FLOAT_ZERO);
    model.enemy_bar_count = FPS_HUD_MODEL_MAX_BARS;
    for (uint32_t index = U32_ZERO; index < model.enemy_bar_count; index += U32_ONE) {
        model.enemy_bars[index] = (FpsHudEnemyBar){.is_visible = true, .bar_width = TEST_HUD_PASS_GLYPH_SIZE,
            .bar_height = TEST_HUD_PASS_GLYPH_SIZE, .fill_width = TEST_HUD_PASS_GLYPH_SIZE};
    }
    ui_widget_tree_begin_frame(&renderer.tree);
    TEST_CHECK_OK(ctx, fps_ui_hud_pass_build(&context));
    TEST_CHECK_TRUE(ctx, renderer.tree.widget_count <= UI_MAX_WIDGETS);
    snapshot.binoculars.state = FPS_BINOCULARS_STATE_ACTIVE;
    snapshot.binoculars.raise_blend = FPS_F32_ONE;
    snapshot.binoculars.zoom_factor = FPS_BINOCULARS_ZOOM_2X;
    ui_widget_tree_begin_frame(&renderer.tree);
    TEST_CHECK_OK(ctx, fps_ui_hud_pass_build(&context));
    TEST_CHECK_U32_EQ(ctx, renderer.tree.widget_count, TEST_HUD_PASS_OPTICS_WIDGETS);
    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&renderer));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

void test_fps_ui_hud_pass_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_HUD_PASS_CASE, test_hud_pass}};
    TestSuiteDesc suite = {TEST_HUD_PASS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
