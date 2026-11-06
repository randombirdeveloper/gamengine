#include "game/test_fps_minimap_floorplan.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_minimap_floorplan.h"
#include "game/test_fps_minimap_floorplan_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"

static void test_floorplan_invalid(TestCaseContext *ctx)
{
    FpsMinimapFloorplan plan = {0};
    FpsRenderSnapshot snapshot = {0};
    FpsHospital hospital = {0};
    UiRect r = { 0.0f, 0.0f, TEST_FPS_MINIMAP_FP_RECT_DIM, TEST_FPS_MINIMAP_FP_RECT_DIM };

    TEST_CHECK_RESULT(ctx, fps_minimap_floorplan_compute(NULL, &hospital, r, TEST_FPS_MINIMAP_FP_RADAR_RANGE, &plan), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_floorplan_compute(&snapshot, NULL, r, TEST_FPS_MINIMAP_FP_RADAR_RANGE, &plan), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_floorplan_compute(&snapshot, &hospital, r, TEST_FPS_MINIMAP_FP_RADAR_RANGE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_floorplan_compute(&snapshot, &hospital, r, 0.0f, &plan), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    UiRect bad_r = { 0.0f, 0.0f, 2.0f, 2.0f };
    TEST_CHECK_RESULT(ctx, fps_minimap_floorplan_compute(&snapshot, &hospital, bad_r, TEST_FPS_MINIMAP_FP_RADAR_RANGE, &plan), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, fps_minimap_floorplan_draw(NULL, &plan), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_minimap_floorplan_draw((FpsUiRenderer *)1, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_floorplan_compute(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.position = vec3_create(TEST_FPS_MINIMAP_FP_PLAYER_X, TEST_FPS_MINIMAP_FP_PLAYER_Y, TEST_FPS_MINIMAP_FP_PLAYER_Z);
    snapshot.player.yaw_degrees = TEST_FPS_MINIMAP_FP_PLAYER_YAW;

    UiRect r = {
        TEST_FPS_MINIMAP_FP_RECT_X, TEST_FPS_MINIMAP_FP_RECT_Y,
        TEST_FPS_MINIMAP_FP_RECT_DIM, TEST_FPS_MINIMAP_FP_RECT_DIM
    };
    FpsMinimapFloorplan plan = {0};
    TEST_CHECK_OK(ctx, fps_minimap_floorplan_compute(&snapshot, &hospital, r, TEST_FPS_MINIMAP_FP_RADAR_RANGE, &plan));

    TEST_CHECK_U32_EQ(ctx, plan.room_count, FPS_HOSPITAL_ROOM_COUNT);
    TEST_CHECK_U32_EQ(ctx, plan.door_count, FPS_HOSPITAL_DOOR_COUNT);
    TEST_CHECK_U32_EQ(ctx, plan.current_room_index, FPS_U32_ZERO);
    TEST_CHECK_TRUE(ctx, plan.rooms[0].is_current);
    TEST_CHECK_TRUE(ctx, plan.rooms[0].is_visible);
    TEST_CHECK_TRUE(ctx, plan.rooms[0].rect.width > 0.0f);
    TEST_CHECK_TRUE(ctx, plan.rooms[0].rect.height > 0.0f);
}

static void test_floorplan_draw(TestCaseContext *ctx)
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

    FpsUiRendererDesc desc = {
        .pipeline = pipe, .sampler = sampler, .white_texture = white,
        .canvas_width = 1280.0f, .canvas_height = 720.0f
    };
    FpsUiRenderer r = {0};
    TEST_CHECK_OK(ctx, fps_ui_renderer_init(&r, tracked, &device, &desc));

    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsRenderSnapshot snapshot = {0};
    snapshot.player.position = vec3_create(0.0f, 0.0f, -18.0f);
    snapshot.player.yaw_degrees = 0.0f;

    UiRect mr = { 1000.0f, 20.0f, TEST_FPS_MINIMAP_FP_RECT_DIM, TEST_FPS_MINIMAP_FP_RECT_DIM };
    FpsMinimapFloorplan plan = {0};
    TEST_CHECK_OK(ctx, fps_minimap_floorplan_compute(&snapshot, &hospital, mr, TEST_FPS_MINIMAP_FP_RADAR_RANGE, &plan));

    uint32_t count_before = r.tree.widget_count;
    TEST_CHECK_OK(ctx, fps_minimap_floorplan_draw(&r, &plan));
    TEST_CHECK_TRUE(ctx, r.tree.widget_count > count_before);

    TEST_CHECK_OK(ctx, fps_ui_renderer_cleanup(&r));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, white));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

void test_fps_minimap_floorplan_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_MINIMAP_FP_CASE_INVALID, test_floorplan_invalid },
        { TEST_FPS_MINIMAP_FP_CASE_COMPUTE, test_floorplan_compute },
        { TEST_FPS_MINIMAP_FP_CASE_DRAW, test_floorplan_draw }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_MINIMAP_FP_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
