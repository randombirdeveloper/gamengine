#include "vfs/test_vfs_backend.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "vfs/test_vfs_backend_defs.h"
#include "vfs/vfs_backend.h"

static EngineResult backend_stream_oom_op(Allocator *failing_alloc, void *user_data)
{
    StringView text = string_view_from_cstr(TEST_VFS_STREAM_PAYLOAD);
    ByteSpan span = byte_span_from_parts((const uint8_t *)text.bytes, text.length_bytes);
    VfsReadStream stream = {0};
    uint8_t *copied = NULL;
    size_t copied_size = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = vfs_memory_stream_open(failing_alloc, span, true, NULL, NULL, &stream);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = vfs_copy_span_to_allocator(failing_alloc, span, &copied, &copied_size);
    if (status == ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(failing_alloc, copied, copied_size));
    }
    engine_result_ignore(vfs_stream_close(&stream));
    return status;
}

static void test_memory_stream_seek_read_and_span_copy(TestCaseContext *ctx)
{
    StringView text = string_view_from_cstr(TEST_VFS_STREAM_PAYLOAD);
    ByteSpan span = byte_span_from_parts((const uint8_t *)text.bytes, text.length_bytes);
    size_t open_counter = SIZE_ZERO;
    bool fault_flag = false;
    VfsReadStream stream = {0};
    char buf[TEST_VFS_STREAM_PAST_END] = {0};
    size_t read_bytes = SIZE_ZERO;
    uint8_t *copied = NULL;
    size_t copied_len = SIZE_ZERO;

    TEST_CHECK_OK(ctx, vfs_memory_stream_open(ctx->allocator, span, true, &open_counter, &fault_flag, &stream));
    TEST_CHECK_SIZE_EQ(ctx, open_counter, SIZE_ONE);
    TEST_CHECK_SIZE_EQ(ctx, stream.total_size_bytes, text.length_bytes);

    TEST_CHECK_OK(ctx, vfs_stream_read(&stream, buf, TEST_VFS_STREAM_CHUNK_LEN, &read_bytes));
    TEST_CHECK_SIZE_EQ(ctx, read_bytes, TEST_VFS_STREAM_CHUNK_LEN);
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(buf, read_bytes), string_view_from_cstr(TEST_VFS_STREAM_EXPECTED_HEAD));

    TEST_CHECK_OK(ctx, vfs_stream_seek(&stream, TEST_VFS_STREAM_SEEK_POS));
    TEST_CHECK_OK(ctx, vfs_stream_read(&stream, buf, sizeof(buf), &read_bytes));
    TEST_CHECK_SIZE_EQ(ctx, read_bytes, TEST_VFS_STREAM_REMAIN_LEN);
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(buf, read_bytes), string_view_from_cstr(TEST_VFS_STREAM_EXPECTED_TAIL));

    TEST_CHECK_OK(ctx, vfs_stream_close(&stream));
    TEST_CHECK_SIZE_EQ(ctx, open_counter, SIZE_ZERO);

    TEST_CHECK_OK(ctx, vfs_copy_span_to_allocator(ctx->allocator, span, &copied, &copied_len));
    TEST_CHECK_SIZE_EQ(ctx, copied_len, text.length_bytes);
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, copied, copied_len));

    TEST_CHECK_OK(
        ctx, vfs_copy_span_to_allocator(ctx->allocator, byte_span_from_parts(NULL, SIZE_ZERO), &copied, &copied_len));
    TEST_CHECK_NULL(ctx, copied);
    TEST_CHECK_SIZE_EQ(ctx, copied_len, SIZE_ZERO);
}

static void test_null_guards_fault_flags_and_oom(TestCaseContext *ctx)
{
    StringView text = string_view_from_cstr(TEST_VFS_STREAM_PAYLOAD);
    ByteSpan span = byte_span_from_parts((const uint8_t *)text.bytes, text.length_bytes);
    bool fault_flag = false;
    VfsReadStream stream = {0};
    VfsBackend empty_backend = {0};
    VfsEntryStat stat = {0};
    char buf[TEST_VFS_STREAM_CHUNK_LEN] = {0};
    size_t read_bytes = SIZE_ZERO;

    TEST_CHECK_RESULT(
        ctx, vfs_backend_stat(&empty_backend, string_view_from_cstr(TEST_VFS_REL_DUMMY), &stat),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_write_atomic(NULL, string_view_from_cstr(TEST_VFS_REL_DUMMY), span),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, vfs_memory_stream_open(ctx->allocator, span, false, NULL, &fault_flag, &stream));
    TEST_CHECK_RESULT(ctx, vfs_stream_seek(&stream, TEST_VFS_STREAM_PAST_END), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    fault_flag = true;
    TEST_CHECK_RESULT(ctx, vfs_stream_read(&stream, buf, sizeof(buf), &read_bytes), ENGINE_RESULT_ERR_VFS_IO_FAILURE);
    TEST_CHECK_RESULT(ctx, vfs_stream_seek(&stream, SIZE_ZERO), ENGINE_RESULT_ERR_VFS_IO_FAILURE);
    TEST_CHECK_OK(ctx, vfs_stream_close(&stream));

    fixture_memory_run_oom_sweep(ctx, backend_stream_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_vfs_backend_cases[] = {
    {TEST_CASE_VFS_BACKEND_MEMORY_STREAM_AND_SPAN, test_memory_stream_seek_read_and_span_copy},
    {TEST_CASE_VFS_BACKEND_GUARDS_FAULTS_AND_OOM, test_null_guards_fault_flags_and_oom}};

void test_vfs_backend_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VFS_BACKEND_SUITE_NAME;
    suite.cases = k_vfs_backend_cases;
    suite.case_count = sizeof(k_vfs_backend_cases) / sizeof(k_vfs_backend_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
