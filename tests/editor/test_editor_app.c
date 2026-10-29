#include "editor/test_editor_app.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_app.h"
#include "editor/test_editor_app_defs.h"
#include "framework/test_assertions.h"

static void test_editor_app_lifecycle_and_run(TestCaseContext *ctx)
{
    EditorApp *app = NULL;
    char *argv[] = {"engine_editor", "--headless"};
    int argc = TEST_EDITOR_APP_ARGC_HEADLESS;

    TEST_CHECK_OK(ctx, editor_app_create(ctx->allocator, argc, argv, &app));
    TEST_CHECK_NOT_NULL(ctx, app);
    TEST_CHECK_TRUE(ctx, editor_app_is_running(app));
    TEST_CHECK_NOT_NULL(ctx, editor_app_get_overlay(app));

    TEST_CHECK_OK(ctx, editor_app_run(app));
    TEST_CHECK_FALSE(ctx, editor_app_is_running(app));

    TEST_CHECK_OK(ctx, editor_app_destroy(app));
}

static void test_editor_app_invalid_arguments(TestCaseContext *ctx)
{
    EditorApp *app = NULL;
    TEST_CHECK_RESULT(ctx, editor_app_create(NULL, TEST_EDITOR_APP_ARGC_ZERO, NULL, &app), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_app_create(ctx->allocator, TEST_EDITOR_APP_ARGC_ZERO, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_app_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_app_run(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_app_is_running(NULL));
    TEST_CHECK_NULL(ctx, editor_app_get_overlay(NULL));
}

static const TestCaseDesc APP_TEST_CASES[] = {
    { TEST_CASE_EDITOR_APP_LIFECYCLE, test_editor_app_lifecycle_and_run },
    { TEST_CASE_EDITOR_APP_INVALID, test_editor_app_invalid_arguments }
};

void test_editor_app_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_EDITOR_APP_SUITE_NAME;
    suite.cases = APP_TEST_CASES;
    suite.case_count = sizeof(APP_TEST_CASES) / sizeof(APP_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
