#include "core/test_engine_app.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_app.h"
#include "core/engine_app_state_types.h"
#include "core/test_engine_app_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static EngineResult engine_app_oom_op(Allocator *allocator, void *user_data)
{
    char *argv[] = {TEST_ENGINE_APP_PROG_NAME, TEST_ENGINE_APP_FLAG_HEADLESS};
    int argc = TEST_ENGINE_APP_CLI_ARG_COUNT;
    EngineApp *app = NULL;
    EngineResult status = engine_app_create(allocator, argc, argv, &app);
    (void)user_data;
    if (status == ENGINE_RESULT_OK) {
        status = engine_app_destroy(app);
    }
    return status;
}

static void test_lifecycle_and_headless_run(TestCaseContext *ctx)
{
    char *argv[] = {TEST_ENGINE_APP_PROG_NAME, TEST_ENGINE_APP_FLAG_HEADLESS};
    int argc = TEST_ENGINE_APP_CLI_ARG_COUNT;
    EngineApp *app = NULL;

    TEST_CHECK_OK(ctx, engine_app_create(ctx->allocator, argc, argv, &app));
    TEST_CHECK_NOT_NULL(ctx, app);
    TEST_CHECK_TRUE(ctx, engine_app_is_running(app));
    TEST_CHECK_OK(ctx, engine_app_run(app));
    TEST_CHECK_FALSE(ctx, engine_app_is_running(app));
    TEST_CHECK_OK(ctx, engine_app_destroy(app));
    TEST_CHECK_OK(ctx, engine_app_create(ctx->allocator, argc, argv, &app));
    app->window.is_open = false;
    TEST_CHECK_OK(ctx, engine_app_run(app));
    TEST_CHECK_FALSE(ctx, engine_app_is_running(app));
    TEST_CHECK_OK(ctx, engine_app_destroy(app));
}

static void test_invalid_arguments_and_oom(TestCaseContext *ctx)
{
    EngineApp *app = NULL;
    char *argv[] = {TEST_ENGINE_APP_PROG_NAME, TEST_ENGINE_APP_FLAG_HEADLESS};
    int argc = TEST_ENGINE_APP_CLI_ARG_COUNT;

    TEST_CHECK_RESULT(
        ctx,
        engine_app_create(NULL, argc, argv, &app),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(
        ctx,
        engine_app_create(ctx->allocator, argc, argv, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(
        ctx,
        engine_app_run(NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(
        ctx,
        engine_app_destroy(NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FALSE(ctx, engine_app_is_running(NULL));

    fixture_memory_run_oom_sweep(ctx, engine_app_oom_op, NULL, TEST_ENGINE_APP_OOM_MAX_CALLS);
}

static const TestCaseDesc k_engine_app_cases[] = {
    {TEST_CASE_ENGINE_APP_LIFECYCLE, test_lifecycle_and_headless_run},
    {TEST_CASE_ENGINE_APP_INVALID_ARGS, test_invalid_arguments_and_oom}};

void test_engine_app_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ENGINE_APP_SUITE_NAME;
    suite.cases = k_engine_app_cases;
    suite.case_count = sizeof(k_engine_app_cases) / sizeof(k_engine_app_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
