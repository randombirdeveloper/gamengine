#include "game/test_fps_gpu_draw_items.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_draw_items.h"
#include "game/test_fps_gpu_draw_items_defs.h"

static void test_items(TestCaseContext *context)
{
    FpsGpuView view = {0};
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(context, fps_gpu_draw_items(&view, &snapshot));
    TEST_CHECK_RESULT(context, fps_gpu_draw_items(NULL, &snapshot), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_draw_items(&view, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_gpu_draw_items_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_DRAW_ITEMS_CASE, test_items}};
    TestSuiteDesc suite = {TEST_GPU_DRAW_ITEMS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
