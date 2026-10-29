#include "core/test_engine_app_pacer.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_app_pacer.h"
#include "core/test_engine_app_pacer_defs.h"
#include "framework/test_assertions.h"

static void test_pacer_lifecycle_and_tick(TestCaseContext *ctx)
{
    EngineAppPacer pacer;
    memset(&pacer, 0, sizeof(EngineAppPacer));
    TEST_CHECK_OK(ctx, engine_app_pacer_init(&pacer, false, TEST_PACER_LARGE_LIMIT));
    TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));

    double delta = engine_app_pacer_begin_frame(&pacer);
    TEST_CHECK_TRUE(ctx, delta >= 0.0);
    engine_app_pacer_end_frame(&pacer, NULL);
    TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));
}

static void test_pacer_headless_limit(TestCaseContext *ctx)
{
    EngineAppPacer pacer;
    memset(&pacer, 0, sizeof(EngineAppPacer));
    TEST_CHECK_OK(ctx, engine_app_pacer_init(&pacer, true, TEST_PACER_HEADLESS_LIMIT));
    TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));

    for (size_t i = 0; i < TEST_PACER_HEADLESS_LIMIT; ++i) {
        TEST_CHECK_TRUE(ctx, engine_app_pacer_is_running(&pacer));
        engine_result_ignore(engine_app_pacer_begin_frame(&pacer));
        engine_app_pacer_end_frame(&pacer, NULL);
    }
    TEST_CHECK_FALSE(ctx, engine_app_pacer_is_running(&pacer));
}

static void test_pacer_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, engine_app_pacer_init(NULL, false, TEST_PACER_LARGE_LIMIT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, engine_app_pacer_begin_frame(NULL) == 0.0);
    engine_app_pacer_end_frame(NULL, NULL);
    TEST_CHECK_FALSE(ctx, engine_app_pacer_is_running(NULL));
}

static const TestCaseDesc PACER_TEST_CASES[] = {
    { TEST_CASE_PACER_LIFECYCLE, test_pacer_lifecycle_and_tick },
    { TEST_CASE_PACER_HEADLESS, test_pacer_headless_limit },
    { TEST_CASE_PACER_INVALID, test_pacer_invalid_args }
};

void test_engine_app_pacer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PACER_SUITE_NAME;
    suite.cases = PACER_TEST_CASES;
    suite.case_count = sizeof(PACER_TEST_CASES) / sizeof(PACER_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
