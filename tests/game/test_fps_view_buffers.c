#include "game/test_fps_view_buffers.h"
#include "fixtures/fixture_fps_game.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_view_buffers.h"
#include "game/test_fps_view_buffers_defs.h"

static EngineResult resize_oom(Allocator *allocator, void *user_data)
{
    (void)user_data;
    FpsView *view = NULL;
    EngineResult status = fps_view_create(allocator, U32_ONE, U32_ONE, &view);
    if (status == ENGINE_RESULT_OK) { status = fps_view_resize(view, U32_TWO, U32_TWO); }
    if (view != NULL) { engine_result_ignore(fps_view_destroy(view)); }
    return status;
}

static void test_small_view(TestCaseContext *context)
{
    FpsView *view = NULL;
    FpsGame *source = NULL;
    FpsRenderSnapshot snapshot = {0};
    FpsRenderSnapshot *game = &snapshot;
    TEST_CHECK_OK(context, fps_view_create(context->allocator, U32_ONE, U32_ONE, &view));
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &source));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(context, fps_view_update(view, game, FPS_F32_ONE));
    TEST_CHECK_OK(context, fps_view_render(view, game, NULL, FPS_F32_ZERO));
    TEST_CHECK_OK(context, fps_view_resize(view, U32_TWO, U32_TWO));
    TEST_CHECK_U32_EQ(context, fps_view_get_width(view), U32_TWO);
    TEST_CHECK_RESULT(context, fps_view_resize(view, UINT32_MAX, U32_TWO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_view_update(view, game, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_view_update(NULL, game, FPS_F32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_view_destroy(view));
    TEST_CHECK_OK(context, fps_game_destroy(source));
}

static void test_resize_oom(TestCaseContext *context)
{
    fixture_memory_run_oom_sweep(context, resize_oom, NULL, TEST_VIEW_BUFFERS_OOM_LIMIT);
}

void test_fps_view_buffers_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_VIEW_BUFFERS_CASE, test_small_view}, {TEST_VIEW_BUFFERS_OOM_CASE, test_resize_oom}};
    TestSuiteDesc suite = {TEST_VIEW_BUFFERS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
