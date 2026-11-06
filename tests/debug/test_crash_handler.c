#include "debug/test_crash_handler.h"
#include <string.h>
#include "debug/crash_handler.h"
#include "debug/test_crash_handler_defs.h"
#include "framework/test_assertions.h"

static void test_init_and_ring_buffers(TestCaseContext *ctx)
{
    CrashContext crash_ctx;
    TEST_CHECK_OK(ctx, crash_handler_init(&crash_ctx));
    TEST_CHECK_U32_EQ(ctx, crash_ctx.log_count, 0u);
    TEST_CHECK_U32_EQ(ctx, crash_ctx.input_count, 0u);
    TEST_CHECK_U32_EQ(ctx, crash_ctx.event_count, 0u);

    for (uint32_t i = 0u; i < 300u; i += 1u) {
        TEST_CHECK_OK(ctx, crash_handler_record_log(&crash_ctx, TEST_CRASH_TEST_LOG));
    }
    TEST_CHECK_U32_EQ(ctx, crash_ctx.log_count, CRASH_LOG_RING_CAPACITY);

    for (uint32_t i = 0u; i < 200u; i += 1u) {
        TEST_CHECK_OK(ctx, crash_handler_record_input(&crash_ctx, i));
        TEST_CHECK_OK(ctx, crash_handler_record_event(&crash_ctx, i));
    }
    TEST_CHECK_U32_EQ(ctx, crash_ctx.input_count, CRASH_INPUT_RING_CAPACITY);
    TEST_CHECK_U32_EQ(ctx, crash_ctx.event_count, CRASH_EVENT_RING_CAPACITY);
}

static void test_path_sanitization(TestCaseContext *ctx)
{
    char sanitized[CRASH_PATH_MAX];
    const char *win_path = "C:\\Users\\Alice\\Desktop\\game\\engine.dll";
    TEST_CHECK_OK(ctx, crash_handler_sanitize_path(win_path, sanitized, CRASH_PATH_MAX));
    TEST_CHECK_TRUE(ctx, strstr(sanitized, "Alice") == NULL);
    TEST_CHECK_TRUE(ctx, strstr(sanitized, "[REDACTED]") != NULL);

    const char *linux_path = "/home/bob/workspace/project";
    TEST_CHECK_OK(ctx, crash_handler_sanitize_path(linux_path, sanitized, CRASH_PATH_MAX));
    TEST_CHECK_TRUE(ctx, strstr(sanitized, "bob") == NULL);
    TEST_CHECK_TRUE(ctx, strstr(sanitized, "[REDACTED]") != NULL);

    const char *clean_path = "D:\\Games\\HospitalFPS\\data";
    TEST_CHECK_OK(ctx, crash_handler_sanitize_path(clean_path, sanitized, CRASH_PATH_MAX));
    TEST_CHECK_CSTR_EQ(ctx, sanitized, clean_path);
}

static void test_report_generation(TestCaseContext *ctx)
{
    CrashContext crash_ctx;
    TEST_CHECK_OK(ctx, crash_handler_init(&crash_ctx));
    TEST_CHECK_OK(ctx, crash_handler_set_checkpoint(&crash_ctx, "reception_desk"));
    TEST_CHECK_OK(ctx, crash_handler_set_hashes(&crash_ctx, 0x1234u, 0x5678u, 0x9abcu));
    TEST_CHECK_OK(ctx, crash_handler_set_memory_stats(&crash_ctx, 4096u, 8192u));

    char report[TEST_CRASH_REPORT_BUF_SIZE];
    size_t out_len = 0u;
    TEST_CHECK_OK(ctx, crash_handler_write_report(&crash_ctx, report, TEST_CRASH_REPORT_BUF_SIZE, &out_len));
    TEST_CHECK_TRUE(ctx, out_len > 0u);
    TEST_CHECK_TRUE(ctx, strstr(report, "reception_desk") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(report, "CRASH REPORT") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(report, "ActiveBytes: 4096") != NULL);
}

static void test_crash_null_guards(TestCaseContext *ctx)
{
    CrashContext crash_ctx;
    char buf[128];
    size_t len = 0u;
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_init(NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_record_log(NULL, "a")));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_record_log(&crash_ctx, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_record_input(NULL, 1u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_record_event(NULL, 1u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_set_checkpoint(NULL, "a")));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_set_checkpoint(&crash_ctx, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_sanitize_path(NULL, buf, 128u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_sanitize_path("a", NULL, 128u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_write_report(NULL, buf, 128u, &len)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_write_report(&crash_ctx, NULL, 128u, &len)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_write_report(&crash_ctx, buf, 0u, &len)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(crash_handler_write_report(&crash_ctx, buf, 128u, NULL)));
}

static const TestCaseDesc k_cases[] = {
    {TEST_CRASH_INIT_AND_RINGS, test_init_and_ring_buffers},
    {TEST_CRASH_PATH_SANITIZE, test_path_sanitization},
    {TEST_CRASH_REPORT_GENERATION, test_report_generation},
    {TEST_CRASH_NULL_GUARDS, test_crash_null_guards}
};

void test_crash_handler_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CRASH_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_CRASH_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
