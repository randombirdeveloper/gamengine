#include "game/test_fps_ui_ink_bounds.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_ui_ink_bounds.h"
#include "game/fps_ui_renderer.h"
#include "game/test_fps_ui_ink_bounds_defs.h"

static void test_ink_bounds_invalid_args(TestCaseContext *ctx)
{
    FpsUiRenderer renderer = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_ink_bounds_validate(NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_ink_bounds_validate(&renderer)));
}

static void test_ink_bounds_uninitialized_pass(TestCaseContext *ctx)
{
    FpsUiRenderer renderer = {0};
    renderer.is_initialized = false;
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_renderer_validate_ink_bounds(&renderer)));
}

void test_fps_ui_ink_bounds_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_INK_BOUNDS_CASE_INVALID, test_ink_bounds_invalid_args },
        { TEST_FPS_UI_INK_BOUNDS_CASE_UNINIT, test_ink_bounds_uninitialized_pass }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_INK_BOUNDS_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
