#include "host/test_host_internal.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_internal.h"
#include "host/test_host_internal_defs.h"

static void test_internal_accessors(TestCaseContext *ctx)
{
    HostConfig config = {0};
    config.is_headless = true;
    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);

    TEST_CHECK_NOT_NULL(ctx, host_internal_get_ecs_world(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_scene_manager(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_history(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_bootstrap(host));
    TEST_CHECK_NOT_NULL(ctx, host_internal_get_subsystems(host));

    TEST_CHECK_OK(ctx, host_destroy(host));
}

static void test_null_guards(TestCaseContext *ctx)
{
    TEST_CHECK_NULL(ctx, host_internal_get_ecs_world(NULL));
    TEST_CHECK_NULL(ctx, host_internal_get_scene_manager(NULL));
    TEST_CHECK_NULL(ctx, host_internal_get_history(NULL));
    TEST_CHECK_NULL(ctx, host_internal_get_bootstrap(NULL));
    TEST_CHECK_NULL(ctx, host_internal_get_subsystems(NULL));
}

static const TestCaseDesc k_cases[] = {
    {TEST_HOST_INTERNAL_ACCESSORS, test_internal_accessors},
    {TEST_HOST_INTERNAL_NULL_GUARDS, test_null_guards}
};

void test_host_internal_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_HOST_INTERNAL_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_HOST_INTERNAL_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
