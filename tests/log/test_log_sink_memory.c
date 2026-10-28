#include "log/test_log_sink_memory.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "log/log_context.h"
#include "log/log_sink_memory.h"
#include "log/test_log_sink_memory_defs.h"

static EngineResult mem_sink_oom_op(Allocator *failing_alloc, void *user_data)
{
    LogMemorySink *sink = NULL;
    EngineResult st = log_sink_memory_create(failing_alloc, TEST_LOG_MEM_SMALL_CAP, &sink);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return log_sink_memory_destroy(sink);
}

static void test_ring_overwrite_order_and_clear(TestCaseContext *ctx)
{
    LogContext *log = NULL;
    LogMemorySink *sink = NULL;
    const LogMemoryEntry *oldest = NULL;
    const LogMemoryEntry *newest = NULL;

    TEST_CHECK_OK(ctx, log_context_create(ctx->allocator, LOG_SEVERITY_TRACE, &log));
    TEST_CHECK_OK(ctx, log_sink_memory_create(ctx->allocator, TEST_LOG_MEM_SMALL_CAP, &sink));
    TEST_CHECK_SIZE_EQ(ctx, log_sink_memory_capacity(sink), TEST_LOG_MEM_SMALL_CAP);
    TEST_CHECK_OK(ctx, log_context_add_sink(log, log_sink_memory_as_sink(sink, false)));

    TEST_CHECK_OK(ctx, log_emit_by_code(log, LOG_SEVERITY_INFO, string_view_from_cstr(TEST_LOG_MEM_CODE_1), NULL, SIZE_ZERO));
    TEST_CHECK_OK(ctx, log_emit_by_code(log, LOG_SEVERITY_INFO, string_view_from_cstr(TEST_LOG_MEM_CODE_2), NULL, SIZE_ZERO));
    TEST_CHECK_OK(ctx, log_emit_by_code(log, LOG_SEVERITY_INFO, string_view_from_cstr(TEST_LOG_MEM_CODE_3), NULL, SIZE_ZERO));

    TEST_CHECK_SIZE_EQ(ctx, log_sink_memory_count(sink), TEST_LOG_MEM_SMALL_CAP);
    oldest = log_sink_memory_entry_at(sink, INDEX_FIRST);
    newest = log_sink_memory_entry_at(sink, INDEX_SECOND);
    TEST_CHECK_NOT_NULL(ctx, oldest);
    TEST_CHECK_NOT_NULL(ctx, newest);
    TEST_CHECK_U64_EQ(ctx, oldest->sequence_number, TEST_LOG_MEM_EXP_SEQ_OLDEST);
    TEST_CHECK_U64_EQ(ctx, newest->sequence_number, TEST_LOG_MEM_EXP_SEQ_NEWEST);

    log_sink_memory_clear(sink);
    TEST_CHECK_SIZE_EQ(ctx, log_sink_memory_count(sink), SIZE_ZERO);

    TEST_CHECK_OK(ctx, log_context_destroy(log));
    TEST_CHECK_OK(ctx, log_sink_memory_destroy(sink));
}

static void test_invalid_arguments_and_oom(TestCaseContext *ctx)
{
    LogMemorySink *sink = NULL;

    TEST_CHECK_RESULT(ctx, log_sink_memory_create(ctx->allocator, SIZE_ZERO, &sink), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, log_sink_memory_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, log_sink_memory_entry_at(NULL, INDEX_FIRST));

    fixture_memory_run_oom_sweep(ctx, mem_sink_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_log_mem_cases[] = {
    {TEST_CASE_LOG_MEM_RING_OVERWRITE_AND_CLEAR, test_ring_overwrite_order_and_clear},
    {TEST_CASE_LOG_MEM_GUARDS_AND_OOM, test_invalid_arguments_and_oom}};

void test_log_sink_memory_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOG_MEM_SUITE_NAME;
    suite.cases = k_log_mem_cases;
    suite.case_count = sizeof(k_log_mem_cases) / sizeof(k_log_mem_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
