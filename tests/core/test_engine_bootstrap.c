#include "core/test_engine_bootstrap.h"
#include "core/core_defs.h"
#include "core/engine_bootstrap.h"
#include "core/test_engine_bootstrap_defs.h"
#include "framework/test_assertions.h"

static void test_engine_bootstrap_guards_fn(TestCaseContext *ctx)
{
    EngineBootstrap boot = {0};
    TEST_CHECK_RESULT(ctx, engine_bootstrap_init(NULL, ctx->allocator, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_bootstrap_init(&boot, NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, engine_bootstrap_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_engine_bootstrap_lifecycle_fn(TestCaseContext *ctx)
{
    EngineBootstrap boot = {0};
    TEST_CHECK_OK(ctx, engine_bootstrap_init(&boot, ctx->allocator, true));
    TEST_CHECK_NOT_NULL(ctx, boot.config_store);
    TEST_CHECK_NOT_NULL(ctx, boot.logger);
    TEST_CHECK_TRUE(ctx, boot.has_vfs);
    TEST_CHECK_OK(ctx, engine_bootstrap_cleanup(&boot));
}

static const TestCaseDesc k_bootstrap_cases[] = {
    {TEST_ENGINE_BOOTSTRAP_CASE_GUARDS, test_engine_bootstrap_guards_fn},
    {TEST_ENGINE_BOOTSTRAP_CASE_LIFECYCLE, test_engine_bootstrap_lifecycle_fn}
};

void test_engine_bootstrap_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ENGINE_BOOTSTRAP_SUITE_NAME;
    suite.cases = k_bootstrap_cases;
    suite.case_count = sizeof(k_bootstrap_cases) / sizeof(k_bootstrap_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
