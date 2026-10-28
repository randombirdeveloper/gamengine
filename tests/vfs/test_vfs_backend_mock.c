#include "vfs/test_vfs_backend_mock.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "vfs/test_vfs_backend_mock_defs.h"
#include "vfs/vfs_backend_mock.h"

static ByteSpan view_to_span(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static EngineResult mock_oom_op(Allocator *failing_alloc, void *user_data)
{
    VfsBackendMock *mock = NULL;
    EngineResult st = vfs_backend_mock_create(failing_alloc, false, &mock);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = vfs_backend_mock_put_file(
        mock, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), view_to_span(TEST_VFS_MOCK_DATA_V1), TEST_VFS_MOCK_TICKS_1);
    if (st == ENGINE_RESULT_OK) {
        st = vfs_backend_mock_put_file(
            mock, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), view_to_span(TEST_VFS_MOCK_DATA_V2), TEST_VFS_MOCK_TICKS_2);
    }
    engine_result_ignore(vfs_backend_mock_destroy(mock));
    return st;
}

static void test_put_overwrite_touch_and_stream(TestCaseContext *ctx)
{
    VfsBackendMock *mock = NULL;
    VfsBackend backend = {0};
    VfsEntryStat stat = {0};
    VfsReadStream stream = {0};
    char buf[TEST_VFS_MOCK_BUF_BYTES] = {0};
    size_t got = SIZE_ZERO;
    uint8_t *empty_bytes = NULL;
    size_t empty_len = SIZE_ZERO;

    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    backend = vfs_backend_mock_as_backend(mock);

    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_VFS_MOCK_FILE_A),
                 view_to_span(TEST_VFS_MOCK_DATA_V1), TEST_VFS_MOCK_TICKS_1));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_VFS_MOCK_FILE_EMPTY),
                 byte_span_from_parts(NULL, SIZE_ZERO), TEST_VFS_MOCK_TICKS_1));
    TEST_CHECK_SIZE_EQ(ctx, vfs_backend_mock_file_count(mock), INDEX_SECOND + SIZE_ONE);

    TEST_CHECK_OK(ctx, vfs_backend_write_atomic(&backend, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), view_to_span(TEST_VFS_MOCK_DATA_V2)));
    TEST_CHECK_OK(ctx, vfs_backend_mock_touch_file(mock, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), TEST_VFS_MOCK_TICKS_2));
    TEST_CHECK_OK(ctx, vfs_backend_stat(&backend, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), &stat));
    TEST_CHECK_U64_EQ(ctx, stat.modified_timestamp_ticks, TEST_VFS_MOCK_TICKS_2);

    TEST_CHECK_OK(ctx, vfs_backend_open_stream(&backend, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), ctx->allocator, &stream));
    TEST_CHECK_SIZE_EQ(ctx, vfs_backend_mock_open_stream_count(mock), SIZE_ONE);
    TEST_CHECK_OK(ctx, vfs_stream_read(&stream, buf, sizeof(buf), &got));
    TEST_CHECK_STR_VIEW_EQ(ctx, string_view_from_parts(buf, got), string_view_from_cstr(TEST_VFS_MOCK_DATA_V2));
    TEST_CHECK_OK(ctx, vfs_stream_close(&stream));
    TEST_CHECK_SIZE_EQ(ctx, vfs_backend_mock_open_stream_count(mock), SIZE_ZERO);

    TEST_CHECK_OK(ctx, vfs_backend_read_all(&backend, string_view_from_cstr(TEST_VFS_MOCK_FILE_EMPTY), ctx->allocator, &empty_bytes, &empty_len));
    TEST_CHECK_NULL(ctx, empty_bytes);
    TEST_CHECK_SIZE_EQ(ctx, empty_len, SIZE_ZERO);

    TEST_CHECK_OK(ctx, vfs_backend_mock_destroy(mock));
}

static void test_fault_injection_and_oom(TestCaseContext *ctx)
{
    VfsBackendMock *mock = NULL;
    VfsBackend backend = {0};
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    VfsReadStream stream = {0};

    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    backend = vfs_backend_mock_as_backend(mock);
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_VFS_MOCK_FILE_A),
                 view_to_span(TEST_VFS_MOCK_DATA_V1), TEST_VFS_MOCK_TICKS_1));

    vfs_backend_mock_set_faults(mock, true, true, true);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_read_all(&backend, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), ctx->allocator, &bytes, &size),
        ENGINE_RESULT_ERR_VFS_IO_FAILURE);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_write_atomic(&backend, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), view_to_span(TEST_VFS_MOCK_DATA_V2)),
        ENGINE_RESULT_ERR_VFS_IO_FAILURE);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_open_stream(&backend, string_view_from_cstr(TEST_VFS_MOCK_FILE_A), ctx->allocator, &stream),
        ENGINE_RESULT_ERR_VFS_IO_FAILURE);

    TEST_CHECK_OK(ctx, vfs_backend_mock_destroy(mock));
    fixture_memory_run_oom_sweep(ctx, mock_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_vfs_mock_cases[] = {
    {TEST_CASE_VFS_MOCK_CRUD_TOUCH_AND_STREAM, test_put_overwrite_touch_and_stream},
    {TEST_CASE_VFS_MOCK_FAULT_INJECTION_AND_OOM, test_fault_injection_and_oom}};

void test_vfs_backend_mock_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VFS_MOCK_SUITE_NAME;
    suite.cases = k_vfs_mock_cases;
    suite.case_count = sizeof(k_vfs_mock_cases) / sizeof(k_vfs_mock_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
