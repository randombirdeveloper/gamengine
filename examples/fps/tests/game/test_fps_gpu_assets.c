#include "game/test_fps_gpu_assets.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_assets.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"

static void test_resize(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    TEST_CHECK_OK(context, fps_gpu_assets_resize(view, TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION));
    uint32_t *previous = view->hud_pixels;
    RhiTextureHandle previous_depth = view->depth;
    fixture.backend.fail_texture_alloc = true;
    TEST_CHECK_TRUE(context, fps_gpu_assets_resize(view, TEST_GPU_FIXTURE_DIMENSION + U32_ONE, TEST_GPU_FIXTURE_DIMENSION) != ENGINE_RESULT_OK);
    TEST_CHECK_TRUE(context, previous == view->hud_pixels);
    TEST_CHECK_U32_EQ(context, previous_depth.slot_index, view->depth.slot_index);
    fixture.backend.fail_texture_alloc = false;
    TEST_CHECK_OK(context, fps_gpu_assets_resize(view, TEST_GPU_FIXTURE_DIMENSION + U32_ONE, TEST_GPU_FIXTURE_DIMENSION));
    TEST_CHECK_OK(context, fps_gpu_assets_resize(view, TEST_GPU_DISPLAY_WIDTH, TEST_GPU_DISPLAY_HEIGHT));
    TEST_CHECK_U32_EQ(context, view->hud_width, TEST_GPU_HUD_WIDTH);
    TEST_CHECK_U32_EQ(context, view->hud_height, TEST_GPU_HUD_HEIGHT);
    TEST_CHECK_RESULT(context, fps_gpu_assets_resize(view, U32_ZERO, U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_assets_init(NULL, &fixture.vfs), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_assets_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_ASSETS_CASE, test_resize}};
    TestSuiteDesc suite = {TEST_GPU_ASSETS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
