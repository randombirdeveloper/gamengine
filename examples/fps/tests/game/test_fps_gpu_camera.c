#include "game/test_fps_gpu_camera.h"
#include "game/test_fps_gpu_camera_defs.h"
#include "game/fps_gpu_camera.h"
#include "core/core_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"

static void test_projection(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = CORE_ZERO_INIT;
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsRenderSettings settings = CORE_ZERO_INIT;
    TEST_CHECK_OK(context, fps_render_settings_load(context->allocator, &fixture.vfs, &settings));
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsRenderSnapshot snapshot = CORE_ZERO_INIT;
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &snapshot));
    Mat4 base = fps_gpu_camera_matrix_snapshot(&snapshot, FPS_F32_ONE, &settings, FLOAT_ZERO, FLOAT_ZERO);
    Mat4 direct = fps_gpu_camera_matrix(&snapshot.player, FPS_F32_ONE, &settings);
    TEST_CHECK_FLOAT_NEAR(context, base.m[MAT4_IDX_0], direct.m[MAT4_IDX_0], MATH_EPSILON_F32);
    snapshot.binoculars.state = FPS_BINOCULARS_STATE_ACTIVE;
    snapshot.binoculars.raise_blend = FPS_F32_ONE;
    snapshot.binoculars.zoom_factor = FPS_BINOCULARS_ZOOM_4X;
    Mat4 zoom = fps_gpu_camera_matrix_snapshot(&snapshot, FPS_F32_ONE, &settings, FLOAT_ZERO, FLOAT_ZERO);
    TEST_CHECK_FLOAT_NEAR(context, zoom.m[MAT4_IDX_0], base.m[MAT4_IDX_0] * FPS_BINOCULARS_ZOOM_4X, MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_destroy(game));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_camera_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_CAMERA_CASE, test_projection}};
    TestSuiteDesc suite = {TEST_GPU_CAMERA_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
