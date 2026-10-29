#include "debug/test_in_game_console.h"
#include <string.h>
#include "core/core_defs.h"
#include "debug/in_game_console.h"
#include "debug/test_in_game_console_defs.h"
#include "framework/test_assertions.h"

static EngineResult ping_cb(
    void *user_data,
    int argc,
    const char **argv,
    char *out_response,
    size_t response_cap)
{
    (void)user_data;
    (void)argc;
    (void)argv;
    if (out_response != NULL && response_cap > strlen(TEST_CONSOLE_CMD_PONG)) {
        memcpy(out_response, TEST_CONSOLE_CMD_PONG, strlen(TEST_CONSOLE_CMD_PONG) + SIZE_ONE);
    }
    return ENGINE_RESULT_OK;
}

static void test_console_guards_fn(TestCaseContext *ctx)
{
    InGameConsole *console = NULL;
    TEST_CHECK_RESULT(ctx, in_game_console_create(NULL, &console), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, in_game_console_create(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, in_game_console_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, in_game_console_register_command(NULL, TEST_CONSOLE_CMD_PING, NULL, ping_cb, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, in_game_console_execute(NULL, TEST_CONSOLE_CMD_PING, NULL, TEST_CONSOLE_COUNT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, in_game_console_is_visible(NULL));
    TEST_CHECK_SIZE_EQ(ctx, in_game_console_history_count(NULL), TEST_CONSOLE_COUNT_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, in_game_console_output_count(NULL), TEST_CONSOLE_COUNT_ZERO);
}

static void test_console_visibility_fn(TestCaseContext *ctx)
{
    InGameConsole *console = NULL;
    TEST_CHECK_OK(ctx, in_game_console_create(ctx->allocator, &console));
    TEST_CHECK_FALSE(ctx, in_game_console_is_visible(console));

    in_game_console_toggle(console);
    TEST_CHECK_TRUE(ctx, in_game_console_is_visible(console));

    in_game_console_toggle(console);
    TEST_CHECK_FALSE(ctx, in_game_console_is_visible(console));

    TEST_CHECK_OK(ctx, in_game_console_destroy(console));
}

static void test_console_execute_fn(TestCaseContext *ctx)
{
    InGameConsole *console = NULL;
    TEST_CHECK_OK(ctx, in_game_console_create(ctx->allocator, &console));

    TEST_CHECK_OK(ctx, in_game_console_register_command(
        console,
        TEST_CONSOLE_CMD_PING,
        TEST_CONSOLE_CMD_PING_DESC,
        ping_cb,
        NULL));

    char resp[TEST_CONSOLE_RESP_CAP] = {0};
    TEST_CHECK_OK(ctx, in_game_console_execute(console, CONSOLE_CMD_HELP, resp, sizeof(resp)));
    TEST_CHECK_NOT_NULL(ctx, strstr(resp, TEST_CONSOLE_CMD_PING));

    memset(resp, CONSOLE_MEMSET_ZERO, sizeof(resp));
    TEST_CHECK_OK(ctx, in_game_console_execute(console, TEST_CONSOLE_LINE_PING, resp, sizeof(resp)));
    TEST_CHECK_CSTR_EQ(ctx, resp, TEST_CONSOLE_CMD_PONG);
    TEST_CHECK_SIZE_EQ(ctx, in_game_console_history_count(console), TEST_CONSOLE_COUNT_TWO);

    memset(resp, CONSOLE_MEMSET_ZERO, sizeof(resp));
    TEST_CHECK_RESULT(ctx, in_game_console_execute(console, TEST_CONSOLE_LINE_UNKNOWN, resp, sizeof(resp)), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, in_game_console_execute(console, TEST_CONSOLE_EMPTY_LINE, resp, sizeof(resp)));

    TEST_CHECK_OK(ctx, in_game_console_destroy(console));
}

static const TestCaseDesc k_console_cases[] = {
    {TEST_CONSOLE_CASE_GUARDS, test_console_guards_fn},
    {TEST_CONSOLE_CASE_VISIBILITY, test_console_visibility_fn},
    {TEST_CONSOLE_CASE_EXECUTE, test_console_execute_fn}
};

void test_in_game_console_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CONSOLE_SUITE_NAME;
    suite.cases = k_console_cases;
    suite.case_count = sizeof(k_console_cases) / sizeof(k_console_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
