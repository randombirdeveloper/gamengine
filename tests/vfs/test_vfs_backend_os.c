#include "vfs/test_vfs_backend_os.h"
#include <stdio.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "vfs/test_vfs_backend_os_defs.h"
#include "vfs/vfs_backend_os.h"

static ByteSpan cstr_to_span(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static EngineResult os_backend_oom_op(Allocator *failing_alloc, void *user_data)
{
    VfsBackendOs *os_back = NULL;
    EngineResult st = vfs_backend_os_create(
        failing_alloc, string_view_from_cstr(TEST_VFS_OS_SCRATCH_ROOT), true, &os_back);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return vfs_backend_os_destroy(os_back);
}

static void test_atomic_write_read_stat_and_stream(TestCaseContext *ctx)
{
    VfsBackendOs *os_back = NULL;
    VfsBackend backend = {0};
    VfsEntryStat stat = {0};
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    VfsReadStream stream = {0};
    char peek_buf[TEST_VFS_OS_STREAM_PEEK_LEN] = {0};
    size_t read_len = SIZE_ZERO;

    (void)remove(TEST_VFS_OS_SCRATCH_FILE);
    TEST_CHECK_OK(
        ctx, vfs_backend_os_create(ctx->allocator, string_view_from_cstr(TEST_VFS_OS_SCRATCH_ROOT), false, &os_back));
    backend = vfs_backend_os_as_backend(os_back);

    TEST_CHECK_OK(
        ctx, vfs_backend_write_atomic(
                 &backend, string_view_from_cstr(TEST_VFS_OS_SCRATCH_FILE), cstr_to_span(TEST_VFS_OS_PAYLOAD_1)));
    TEST_CHECK_OK(
        ctx, vfs_backend_write_atomic(
                 &backend, string_view_from_cstr(TEST_VFS_OS_SCRATCH_FILE), cstr_to_span(TEST_VFS_OS_PAYLOAD_2)));

    TEST_CHECK_OK(ctx, vfs_backend_stat(&backend, string_view_from_cstr(TEST_VFS_OS_SCRATCH_FILE), &stat));
    TEST_CHECK_TRUE(ctx, stat.exists);
    TEST_CHECK_TRUE(ctx, stat.is_writable);

    TEST_CHECK_OK(
        ctx, vfs_backend_read_all(
                 &backend, string_view_from_cstr(TEST_VFS_OS_SCRATCH_FILE), ctx->allocator, &bytes, &size));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts((const char *)bytes, size), string_view_from_cstr(TEST_VFS_OS_PAYLOAD_2));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, bytes, size));

    TEST_CHECK_OK(
        ctx, vfs_backend_open_stream(
                 &backend, string_view_from_cstr(TEST_VFS_OS_SCRATCH_FILE), ctx->allocator, &stream));
    TEST_CHECK_OK(ctx, vfs_stream_read(&stream, peek_buf, sizeof(peek_buf), &read_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(peek_buf, read_len), string_view_from_cstr(TEST_VFS_OS_STREAM_PEEK_EXP));
    TEST_CHECK_OK(ctx, vfs_stream_close(&stream));

    TEST_CHECK_OK(ctx, vfs_backend_os_destroy(os_back));
    (void)remove(TEST_VFS_OS_SCRATCH_FILE);
}

static void test_readonly_missing_and_oom(TestCaseContext *ctx)
{
    VfsBackendOs *ro_back = NULL;
    VfsBackend backend = {0};
    VfsEntryStat stat = {0};
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;

    TEST_CHECK_RESULT(
        ctx, vfs_backend_os_create(NULL, string_view_from_cstr(TEST_VFS_OS_SCRATCH_ROOT), true, &ro_back),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(
        ctx, vfs_backend_os_create(ctx->allocator, string_view_from_cstr(TEST_VFS_OS_SCRATCH_ROOT), true, &ro_back));
    backend = vfs_backend_os_as_backend(ro_back);

    TEST_CHECK_RESULT(
        ctx, vfs_backend_stat(&backend, string_view_from_cstr(TEST_VFS_OS_MISSING_FILE), &stat),
        ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_read_all(&backend, string_view_from_cstr(TEST_VFS_OS_MISSING_FILE), ctx->allocator, &bytes, &size),
        ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_write_atomic(
                 &backend, string_view_from_cstr(TEST_VFS_OS_SCRATCH_FILE), cstr_to_span(TEST_VFS_OS_PAYLOAD_1)),
        ENGINE_RESULT_ERR_VFS_IO_FAILURE);

    TEST_CHECK_OK(ctx, vfs_backend_os_destroy(ro_back));
    fixture_memory_run_oom_sweep(ctx, os_backend_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_vfs_os_cases[] = {
    {TEST_CASE_VFS_OS_ATOMIC_WRITE_READ_AND_STREAM, test_atomic_write_read_stat_and_stream},
    {TEST_CASE_VFS_OS_READONLY_MISSING_AND_OOM, test_readonly_missing_and_oom}};

void test_vfs_backend_os_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VFS_OS_SUITE_NAME;
    suite.cases = k_vfs_os_cases;
    suite.case_count = sizeof(k_vfs_os_cases) / sizeof(k_vfs_os_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
