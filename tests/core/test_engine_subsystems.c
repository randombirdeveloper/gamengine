#include "core/test_engine_subsystems.h"
#include "core/core_defs.h"
#include "core/engine_subsystems.h"
#include "core/test_engine_subsystems_defs.h"
#include "framework/test_assertions.h"

static void test_engine_subsystems_guards_fn(TestCaseContext *ctx)
{
    EngineSubsystems sub = {0};
    TEST_CHECK_RESULT(ctx, engine_subsystems_init(NULL, ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_subsystems_init(&sub, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_subsystems_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_engine_subsystems_lifecycle_fn(TestCaseContext *ctx)
{
    EngineSubsystems sub = {0};
    TEST_CHECK_OK(ctx, engine_subsystems_init(&sub, ctx->allocator, NULL));
    TEST_CHECK_TRUE(ctx, sub.is_initialized);
    TEST_CHECK_OK(ctx, engine_subsystems_cleanup(&sub));
    TEST_CHECK_FALSE(ctx, sub.is_initialized);
}

static const TestCaseDesc k_subsystems_cases[] = {
    {TEST_ENGINE_SUBSYSTEMS_CASE_GUARDS, test_engine_subsystems_guards_fn},
    {TEST_ENGINE_SUBSYSTEMS_CASE_LIFECYCLE, test_engine_subsystems_lifecycle_fn}
};

void test_engine_subsystems_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ENGINE_SUBSYSTEMS_SUITE_NAME;
    suite.cases = k_subsystems_cases;
    suite.case_count = sizeof(k_subsystems_cases) / sizeof(k_subsystems_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
