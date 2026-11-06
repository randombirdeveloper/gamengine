#include "game/test_fps_settings.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_settings.h"
#include "game/test_fps_settings_defs.h"

static void test_settings_defaults(TestCaseContext *ctx)
{
    FpsSettings s = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_default(NULL)));
    TEST_CHECK_OK(ctx, fps_settings_default(&s));
    TEST_CHECK_TRUE(ctx, strcmp(s.general.locale, FPS_SETTINGS_DEFAULT_LOCALE) == (int)INDEX_FIRST);
    TEST_CHECK_FLOAT_NEAR(ctx, s.general.text_scale, FPS_SETTINGS_DEFAULT_SCALE, TEST_FPS_SETTINGS_EPSILON);
    TEST_CHECK_TRUE(ctx, s.general.show_fps);
    TEST_CHECK_U32_EQ(ctx, s.graphics.width, FPS_SETTINGS_DEFAULT_WIDTH);
    TEST_CHECK_U32_EQ(ctx, s.graphics.height, FPS_SETTINGS_DEFAULT_HEIGHT);
    TEST_CHECK_FLOAT_NEAR(ctx, s.graphics.fov_degrees, FPS_SETTINGS_DEFAULT_FOV, TEST_FPS_SETTINGS_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, s.audio.master_volume, FPS_SETTINGS_VOL_DEFAULT_MASTER, TEST_FPS_SETTINGS_EPSILON);
}

static void test_settings_validate(TestCaseContext *ctx)
{
    FpsSettings s = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_validate(NULL)));
    TEST_CHECK_OK(ctx, fps_settings_default(&s));
    TEST_CHECK_OK(ctx, fps_settings_validate(&s));

    s.general.text_scale = TEST_FPS_SETTINGS_INVALID_SCALE;
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_validate(&s)));
    s.general.text_scale = FPS_SETTINGS_DEFAULT_SCALE;

    s.graphics.width = TEST_FPS_SETTINGS_INVALID_WIDTH;
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_validate(&s)));
    s.graphics.width = FPS_SETTINGS_DEFAULT_WIDTH;

    s.graphics.fov_degrees = TEST_FPS_SETTINGS_INVALID_FOV;
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_validate(&s)));
    s.graphics.fov_degrees = FPS_SETTINGS_DEFAULT_FOV;

    s.audio.master_volume = TEST_FPS_SETTINGS_INVALID_VOLUME;
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_validate(&s)));
}

void test_fps_settings_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SETTINGS_CASE_DEFAULTS, test_settings_defaults },
        { TEST_FPS_SETTINGS_CASE_VALIDATE, test_settings_validate }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SETTINGS_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
