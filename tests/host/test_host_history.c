#include "host/test_host_history.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_history.h"
#include "host/test_host_history_defs.h"

static void test_host_history_operations(TestCaseContext *ctx)
{
    HostConfig config = {0};
    config.is_headless = true;

    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);

    TEST_CHECK_FALSE(ctx, host_history_can_undo(host));
    TEST_CHECK_FALSE(ctx, host_history_can_redo(host));
    TEST_CHECK_U32_EQ(ctx, host_history_count(host), HOST_U32_ZERO);

    res = host_history_clear(host);
    TEST_CHECK_OK(ctx, res);

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_history_invalid_args(TestCaseContext *ctx)
{
    EngineResult res = host_history_undo(NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_history_redo(NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FALSE(ctx, host_history_can_undo(NULL));
    TEST_CHECK_FALSE(ctx, host_history_can_redo(NULL));

    res = host_history_clear(NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_U32_EQ(ctx, host_history_count(NULL), HOST_U32_ZERO);
}

static const TestCaseDesc HOST_HISTORY_TEST_CASES[] = {
    { TEST_CASE_HOST_HISTORY_OPERATIONS, test_host_history_operations },
    { TEST_CASE_HOST_HISTORY_INVALID_ARGS, test_host_history_invalid_args }
};

void test_host_history_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_HOST_HISTORY_SUITE_NAME,
        .cases = HOST_HISTORY_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_HISTORY_TEST_CASES) / sizeof(HOST_HISTORY_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
