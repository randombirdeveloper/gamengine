#include "game/test_fps_gpu_frame.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_frame.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "game/test_fps_gpu_snapshot_defs.h"

static void test_frame(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    FpsGpuView *view = NULL;
    FpsGame *source = NULL;
    FpsRenderSnapshot snapshot = {0};
    FpsRenderSnapshot *game = &snapshot;
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &source));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    TEST_CHECK_OK(context, fps_gpu_assets_resize(view, TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION));
    TEST_CHECK_OK(context, fps_gpu_frame_prepare_hud(view, game));
    TEST_CHECK_OK(context, fps_gpu_frame_record(view, game, fixture.backend.swapchain_texture));
    TEST_CHECK_TRUE(context, view->commands.command_count > U32_ZERO);
    game->binoculars.state = FPS_BINOCULARS_STATE_ACTIVE;
    game->binoculars.raise_blend = FPS_F32_ONE;
    for (uint32_t mode = U32_ZERO; mode < FPS_BINOCULARS_MODE_COUNT; mode += U32_ONE) {
        game->binoculars.thermal_mode = mode;
        TEST_CHECK_OK(context, fps_gpu_frame_prepare_hud(view, game));
        TEST_CHECK_OK(context, fps_gpu_frame_record(view, game, fixture.backend.swapchain_texture));
        TEST_CHECK_FLOAT_NEAR(context, view->thermal_surface.x, FPS_F32_ONE, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(context, view->thermal_surface.y, (float)mode, MATH_EPSILON_F32);
    }
    game->binoculars.state = FPS_BINOCULARS_STATE_STOWED;
    game->binoculars.raise_blend = FPS_F32_ZERO;
    TEST_CHECK_OK(context, fps_gpu_frame_record(view, game, fixture.backend.swapchain_texture));
    TEST_CHECK_FLOAT_NEAR(context, view->thermal_surface.x, FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_RESULT(context, fps_gpu_frame_record(NULL, game, fixture.backend.swapchain_texture), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    game->weapons.active_slot = FPS_WEAPON_COUNT;
    TEST_CHECK_RESULT(context, fps_gpu_frame_prepare_hud(view, game), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    TEST_CHECK_OK(context, fps_game_destroy(source));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_frame_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_GPU_FRAME_CASE, test_frame}};
    TestSuiteDesc suite = {TEST_FPS_GPU_FRAME_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
