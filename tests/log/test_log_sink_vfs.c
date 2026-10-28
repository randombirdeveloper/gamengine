#include "log/test_log_sink_vfs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "log/log_context.h"
#include "log/log_sink_vfs.h"
#include "log/test_log_sink_vfs_defs.h"
#include "vfs/vfs_backend_mock.h"

static EngineResult vfs_sink_oom_op(Allocator *failing_alloc, void *user_data)
{
    VfsContext *vfs = (VfsContext *)user_data;
    LogVfsSink *sink = NULL;
    EngineResult st = log_sink_vfs_create(
        failing_alloc, vfs, string_view_from_cstr(TEST_LOG_VFS_URI), false, &sink);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return log_sink_vfs_destroy(sink);
}

static void test_format_fields_and_flush_to_vfs(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    LogContext *log = NULL;
    LogVfsSink *vfs_sink = NULL;
    uint8_t *persisted = NULL;
    size_t persisted_len = SIZE_ZERO;
    LogField fields[] = {
        log_field_int64(string_view_from_cstr(TEST_LOG_VFS_KEY_COUNT), TEST_LOG_VFS_VAL_COUNT),
        log_field_float64(string_view_from_cstr(TEST_LOG_VFS_KEY_MS), TEST_LOG_VFS_VAL_MS),
        log_field_bool(string_view_from_cstr(TEST_LOG_VFS_KEY_OK), true),
        log_field_string(string_view_from_cstr(TEST_LOG_VFS_KEY_SCHEME), string_view_from_cstr(TEST_LOG_VFS_VAL_SCHEME))};

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_LOG_VFS_SCHEME),
                 TEST_LOG_VFS_PRIO, vfs_backend_mock_as_backend(mock), true));

    TEST_CHECK_OK(ctx, log_context_create(ctx->allocator, LOG_SEVERITY_INFO, &log));
    TEST_CHECK_OK(
        ctx, log_sink_vfs_create(
                 ctx->allocator, &vfs, string_view_from_cstr(TEST_LOG_VFS_URI), true, &vfs_sink));
    TEST_CHECK_OK(ctx, log_context_add_sink(log, log_sink_vfs_as_sink(vfs_sink, true)));

    TEST_CHECK_OK(
        ctx, log_emit_by_code(
                 log, LOG_SEVERITY_INFO, string_view_from_cstr(TEST_LOG_VFS_CODE),
                 fields, sizeof(fields) / sizeof(fields[INDEX_FIRST])));

    TEST_CHECK_OK(
        ctx, vfs_context_read_entire_file(
                 &vfs, string_view_from_cstr(TEST_LOG_VFS_URI), ctx->allocator, &persisted, &persisted_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts((const char *)persisted, persisted_len),
        string_view_from_cstr(TEST_LOG_VFS_EXPECTED_LINE));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, persisted, persisted_len));

    TEST_CHECK_OK(ctx, log_context_destroy(log));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_io_fault_propagation_and_oom(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *ro_mock = NULL;
    LogVfsSink *sink = NULL;

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &ro_mock));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_LOG_VFS_SCHEME),
                 TEST_LOG_VFS_PRIO, vfs_backend_mock_as_backend(ro_mock), true));

    TEST_CHECK_OK(
        ctx, log_sink_vfs_create(
                 ctx->allocator, &vfs, string_view_from_cstr(TEST_LOG_VFS_URI), false, &sink));
    TEST_CHECK_RESULT(ctx, log_sink_vfs_flush(sink), ENGINE_RESULT_ERR_VFS_IO_FAILURE);
    TEST_CHECK_OK(ctx, log_sink_vfs_destroy(sink));

    fixture_memory_run_oom_sweep(ctx, vfs_sink_oom_op, &vfs, FIXTURE_OOM_DEFAULT_MAX_CALLS);
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static const TestCaseDesc k_log_vfs_cases[] = {
    {TEST_CASE_LOG_VFS_EMIT_FORMAT_AND_PERSIST, test_format_fields_and_flush_to_vfs},
    {TEST_CASE_LOG_VFS_IO_FAILURE_AND_OOM, test_io_fault_propagation_and_oom}};

void test_log_sink_vfs_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOG_VFS_SUITE_NAME;
    suite.cases = k_log_vfs_cases;
    suite.case_count = sizeof(k_log_vfs_cases) / sizeof(k_log_vfs_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
