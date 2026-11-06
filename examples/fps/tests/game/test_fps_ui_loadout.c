#include "game/test_fps_ui_loadout.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_ui_hud_widgets.h"
#include "game/fps_ui_loadout.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_ui_loadout_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

static void test_loadout_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_ui_loadout_build(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsUiHudWidgetsContext hctx = {0};
    TEST_CHECK_RESULT(ctx, fps_ui_loadout_build(&hctx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_loadout_cards(TestCaseContext *ctx)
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
        .width = TEST_FPS_UI_LOADOUT_TEX_DIM, .height = TEST_FPS_UI_LOADOUT_TEX_DIM,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING | RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &white));

    FpsUiRendererDesc desc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = TEST_FPS_UI_LOADOUT_SCREEN_W, .canvas_height = TEST_FPS_UI_LOADOUT_SCREEN_H
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));

    FpsRenderSnapshot snapshot = {0};
    snapshot.weapons.loadout[FPS_LOADOUT_SLOT_PRIMARY] = FPS_WEAPON_AK47;
    snapshot.weapons.loadout[FPS_LOADOUT_SLOT_SECONDARY] = FPS_WEAPON_SNIPER;
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.slots[FPS_WEAPON_AK47].is_unlocked = true;
    snapshot.weapons.slots[FPS_WEAPON_SNIPER].is_unlocked = true;

    FpsUiHudWidgetsContext hctx = { .renderer = &r, .snapshot = &snapshot };
    uint32_t count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_ui_loadout_build(&hctx));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    snapshot.weapons.loadout[FPS_LOADOUT_SLOT_PRIMARY] = FPS_LOADOUT_SLOT_NONE;
    snapshot.weapons.loadout[FPS_LOADOUT_SLOT_SECONDARY] = FPS_LOADOUT_SLOT_NONE;
    count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_ui_loadout_build(&hctx));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

void test_fps_ui_loadout_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_LOADOUT_CASE_GUARDS, test_loadout_guards },
        { TEST_FPS_UI_LOADOUT_CASE_EQUIPPED, test_loadout_cards }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_UI_LOADOUT_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
