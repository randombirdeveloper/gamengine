#include "game/test_fps_ui_preferences.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_ui_preferences.h"
#include "game/test_fps_ui_preferences_defs.h"

static void test_default(TestCaseContext *ctx)
{
    FpsMenuPreferences preferences = {0};
    TEST_CHECK_OK(ctx, fps_ui_menu_prefs_default(&preferences));
    TEST_CHECK_U32_EQ(ctx, preferences.version, FPS_MENU_PREFS_VERSION);
    TEST_CHECK_TRUE(ctx, strcmp(preferences.locale, FPS_MENU_DEFAULT_LOCALE) == (int)FPS_MENU_U32_ZERO);
    TEST_CHECK_FLOAT_NEAR(ctx, preferences.text_scale, FPS_MENU_DEFAULT_SCALE, FPS_MENU_F32_ZERO);
}

static void test_guards(TestCaseContext *ctx)
{
    FpsMenuPreferences preferences = {0};
    TEST_CHECK_RESULT(ctx, fps_ui_menu_prefs_default(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_menu_prefs_load(&preferences, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_menu_prefs_save(&preferences, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CASES[] = {
    { TEST_FPS_UI_PREFERENCES_CASE_DEFAULT, test_default },
    { TEST_FPS_UI_PREFERENCES_CASE_GUARDS, test_guards }
};

void test_fps_ui_preferences_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_PREFERENCES_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
