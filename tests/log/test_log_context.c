#include "log/test_log_context.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "log/log_context.h"
#include "log/log_defs.h"
#include "log/log_sink_memory.h"
#include "log/test_log_context_defs.h"

static EngineResult log_ctx_oom_op(Allocator *failing_alloc, void *user_data)
{
    LogContext *log = NULL;
    EngineResult st = log_context_create(failing_alloc, LOG_SEVERITY_INFO, &log);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = log_emit_by_code(log, LOG_SEVERITY_INFO, string_view_from_cstr(TEST_LOG_CODE_BOOT), NULL, SIZE_ZERO);
    engine_result_ignore(log_context_destroy(log));
    return st;
}

static void test_severity_parse_filter_and_structured_emit(TestCaseContext *ctx)
{
    LogSeverity parsed_sev = LOG_SEVERITY_TRACE;
    LogContext *log = NULL;
    LogMemorySink *mem_sink = NULL;
    const LogMemoryEntry *entry = NULL;
    LogField fields[] = {
        log_field_int64(string_view_from_cstr(TEST_LOG_FIELD_ENTITIES), TEST_LOG_VAL_ENTITIES),
        log_field_float64(string_view_from_cstr(TEST_LOG_FIELD_FPS), TEST_LOG_VAL_FPS),
        log_field_bool(string_view_from_cstr(TEST_LOG_FIELD_VSYNC), true),
        log_field_string(string_view_from_cstr(TEST_LOG_FIELD_LOCALE), string_view_from_cstr(TEST_LOG_VAL_LOCALE))};

    TEST_CHECK_OK(ctx, log_severity_parse(string_view_from_cstr(LOG_SEVERITY_NAME_INFO), &parsed_sev));
    TEST_CHECK_TRUE(ctx, parsed_sev == LOG_SEVERITY_INFO);

    TEST_CHECK_OK(ctx, log_context_create(ctx->allocator, parsed_sev, &log));
    TEST_CHECK_OK(ctx, log_sink_memory_create(ctx->allocator, TEST_LOG_MEM_CAP, &mem_sink));
    TEST_CHECK_OK(ctx, log_context_add_sink(log, log_sink_memory_as_sink(mem_sink, false)));

    TEST_CHECK_OK(
        ctx, log_emit_by_code(log, LOG_SEVERITY_DEBUG, string_view_from_cstr(TEST_LOG_CODE_TRACE), NULL, SIZE_ZERO));
    TEST_CHECK_U64_EQ(ctx, log_context_dropped_count(log), U64_ONE);
    TEST_CHECK_U64_EQ(ctx, log_context_emitted_count(log), U64_ZERO);

    TEST_CHECK_OK(
        ctx, log_emit_by_code(
                 log, LOG_SEVERITY_WARN, string_view_from_cstr(TEST_LOG_CODE_BOOT),
                 fields, sizeof(fields) / sizeof(fields[INDEX_FIRST])));
    TEST_CHECK_U64_EQ(ctx, log_context_emitted_count(log), U64_ONE);
    TEST_CHECK_OK(ctx, log_context_flush(log));

    entry = log_sink_memory_entry_at(mem_sink, INDEX_FIRST);
    TEST_CHECK_NOT_NULL(ctx, entry);
    TEST_CHECK_STR_VIEW_EQ(ctx, log_memory_entry_code_view(entry), string_view_from_cstr(TEST_LOG_CODE_BOOT));
    TEST_CHECK_SIZE_EQ(ctx, entry->field_count, sizeof(fields) / sizeof(fields[INDEX_FIRST]));

    TEST_CHECK_OK(ctx, log_context_destroy(log));
    TEST_CHECK_OK(ctx, log_sink_memory_destroy(mem_sink));
}

static void test_invalid_inputs_sink_cap_and_oom(TestCaseContext *ctx)
{
    LogSeverity sev = LOG_SEVERITY_INFO;
    LogContext *log = NULL;
    LogField too_many[LOG_MAX_RECORD_FIELDS + SIZE_ONE] = {0};

    TEST_CHECK_RESULT(
        ctx, log_severity_parse(string_view_from_cstr(TEST_LOG_BAD_SEV), &sev),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);

    TEST_CHECK_OK(ctx, log_context_create(ctx->allocator, LOG_SEVERITY_INFO, &log));
    TEST_CHECK_RESULT(
        ctx, log_emit_by_code(
                 log, LOG_SEVERITY_ERROR, string_view_from_cstr(TEST_LOG_CODE_BOOT),
                 too_many, LOG_MAX_RECORD_FIELDS + SIZE_ONE),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(ctx, log_context_add_sink(log, (LogSink)CORE_ZERO_INIT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, log_context_destroy(log));

    fixture_memory_run_oom_sweep(ctx, log_ctx_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_log_ctx_cases[] = {
    {TEST_CASE_LOG_CTX_SEVERITY_FILTER_AND_FIELDS, test_severity_parse_filter_and_structured_emit},
    {TEST_CASE_LOG_CTX_INVALID_INPUTS_AND_OOM, test_invalid_inputs_sink_cap_and_oom}};

void test_log_context_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOG_CTX_SUITE_NAME;
    suite.cases = k_log_ctx_cases;
    suite.case_count = sizeof(k_log_ctx_cases) / sizeof(k_log_ctx_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
