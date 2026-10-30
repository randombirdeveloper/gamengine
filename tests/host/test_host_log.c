#include "host/test_host_log.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "host/host_log.h"
#include "host/test_host_log_defs.h"
#include "memory/failing_allocator.h"

typedef struct TestLogCallbackCapture {
    int32_t received_level;
    uint32_t call_count;
    uint32_t user_data_val;
    char last_msg[HOST_LOG_MSG_MAX];
} TestLogCallbackCapture;

static void on_test_log_callback(
    int32_t level,
    const char *message,
    void *user_data)
{
    TestLogCallbackCapture *cap = (TestLogCallbackCapture *)user_data;
    if (cap != NULL) {
        cap->received_level = level;
        cap->call_count += TEST_HOST_LOG_ONE_U32;
        if (message != NULL) {
            size_t len = strlen(message);
            if (len >= sizeof(cap->last_msg)) {
                len = sizeof(cap->last_msg) - TEST_HOST_LOG_ONE_U32;
            }
            memcpy(cap->last_msg, message, len);
            cap->last_msg[len] = HOST_CHAR_NULL;
        }
    }
}

static void test_host_log_create_and_emit(TestCaseContext *ctx)
{
    TestLogCallbackCapture capture = {0};
    capture.user_data_val = TEST_HOST_LOG_USER_DATA_MAGIC;

    LogSink sink = {0};
    HostLogSinkState *state = NULL;
    EngineResult res = host_log_sink_create(
        ctx->allocator,
        on_test_log_callback,
        &capture,
        &sink,
        &state);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, sink.vtable);
    TEST_CHECK_NOT_NULL(ctx, state);

    LogRecord record = {0};
    record.severity = LOG_SEVERITY_WARN;
    record.diagnostic_code_view = string_view_from_cstr(TEST_HOST_LOG_MSG);

    res = sink.vtable->write_record(sink.state, &record);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, capture.call_count, TEST_HOST_LOG_ONE_U32);
    TEST_CHECK_I64_EQ(ctx, (int64_t)capture.received_level, (int64_t)HOST_LOG_LEVEL_WARN);
    TEST_CHECK_CSTR_EQ(ctx, capture.last_msg, TEST_HOST_LOG_MSG);

    res = sink.vtable->flush(sink.state);
    TEST_CHECK_OK(ctx, res);

    res = host_log_sink_destroy(state);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_log_invalid_args(TestCaseContext *ctx)
{
    LogSink sink = {0};
    HostLogSinkState *state = NULL;

    EngineResult res = host_log_sink_create(NULL, NULL, NULL, &sink, &state);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_log_sink_create(ctx->allocator, NULL, NULL, NULL, &state);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_log_sink_create(ctx->allocator, NULL, NULL, &sink, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_log_sink_destroy(NULL);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_log_oom(TestCaseContext *ctx)
{
    FailingAllocator failer;
    Allocator *fail_alloc = NULL;
    EngineResult res = failing_allocator_init(
        &failer,
        ctx->allocator,
        TEST_HOST_LOG_OOM_COUNT,
        false,
        &fail_alloc);
    TEST_CHECK_OK(ctx, res);

    LogSink sink = {0};
    HostLogSinkState *state = NULL;
    res = host_log_sink_create(fail_alloc, NULL, NULL, &sink, &state);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_NULL(ctx, state);
}

static const TestCaseDesc HOST_LOG_TEST_CASES[] = {
    { TEST_CASE_HOST_LOG_CREATE_AND_EMIT, test_host_log_create_and_emit },
    { TEST_CASE_HOST_LOG_INVALID_ARGS, test_host_log_invalid_args },
    { TEST_CASE_HOST_LOG_OOM, test_host_log_oom }
};

void test_host_log_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_HOST_LOG_SUITE_NAME,
        .cases = HOST_LOG_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_LOG_TEST_CASES) / sizeof(HOST_LOG_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
