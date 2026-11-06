#include "game/test_fps_settings_apply.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_settings_apply.h"
#include "game/test_fps_settings_apply_defs.h"

static void test_settings_apply_invalid(TestCaseContext *ctx)
{
    FpsSettings s = {0};
    FpsSettingsApplyContext actx = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_apply(NULL, &actx)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_apply(&s, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_apply(&s, &actx)));
}

static void test_settings_apply_all(TestCaseContext *ctx)
{
    FpsSettings s = {0};
    TEST_CHECK_OK(ctx, fps_settings_default(&s));
    s.graphics.fov_degrees = TEST_FPS_SETTINGS_APPLY_TEST_FOV;

    PlatformWindow window = {0};
    FpsRenderSettings rs = {0};
    FpsSettingsApplyContext actx = {
        .window = &window,
        .audio = NULL,
        .i18n = NULL,
        .render_settings = &rs
    };

    TEST_CHECK_OK(ctx, fps_settings_apply(&s, &actx));
    TEST_CHECK_FLOAT_NEAR(ctx, rs.fov_degrees, TEST_FPS_SETTINGS_APPLY_TEST_FOV, TEST_FPS_SETTINGS_APPLY_EPSILON);
    TEST_CHECK_U32_EQ(ctx, window.current_width, s.graphics.width);
    TEST_CHECK_U32_EQ(ctx, window.current_height, s.graphics.height);
}

void test_fps_settings_apply_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SETTINGS_APPLY_CASE_INVALID, test_settings_apply_invalid },
        { TEST_FPS_SETTINGS_APPLY_CASE_APPLY, test_settings_apply_all }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SETTINGS_APPLY_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
