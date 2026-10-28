#include "vfs/test_vfs_backend_archive.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "vfs/test_vfs_backend_archive_defs.h"
#include "vfs/vfs_archive_format.h"
#include "vfs/vfs_backend_archive.h"

static ByteSpan str_span(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static EngineResult archive_backend_oom_op(Allocator *failing_alloc, void *user_data)
{
    const ByteSpan *blob_span = (const ByteSpan *)user_data;
    VfsBackendArchive *arch = NULL;
    EngineResult st = vfs_backend_archive_create_from_bytes(failing_alloc, *blob_span, true, &arch);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return vfs_backend_archive_destroy(arch);
}

static void test_mount_archive_read_stat_and_stream(TestCaseContext *ctx)
{
    VfsArchiveBuildEntry entries[] = {
        {string_view_from_cstr(TEST_VFS_ARCH_PATH_HERO), str_span(TEST_VFS_ARCH_DATA_HERO), TEST_VFS_ARCH_TICKS},
        {string_view_from_cstr(TEST_VFS_ARCH_PATH_LEVEL), str_span(TEST_VFS_ARCH_DATA_LEVEL), TEST_VFS_ARCH_TICKS}};
    uint8_t *blob = NULL;
    size_t blob_size = SIZE_ZERO;
    VfsBackendArchive *arch = NULL;
    VfsBackend backend = {0};
    VfsEntryStat stat = {0};
    uint8_t *file_bytes = NULL;
    size_t file_size = SIZE_ZERO;
    VfsReadStream stream = {0};
    char stream_buf[TEST_VFS_ARCH_BUF_CAP] = {0};
    size_t stream_read = SIZE_ZERO;

    TEST_CHECK_OK(
        ctx, vfs_archive_pack_to_buffer(
                 ctx->allocator, entries, sizeof(entries) / sizeof(entries[INDEX_FIRST]), &blob, &blob_size));
    TEST_CHECK_OK(
        ctx, vfs_backend_archive_create_from_bytes(
                 ctx->allocator, byte_span_from_parts(blob, blob_size), true, &arch));
    TEST_CHECK_SIZE_EQ(ctx, vfs_backend_archive_entry_count(arch), INDEX_SECOND + SIZE_ONE);
    backend = vfs_backend_archive_as_backend(arch);

    TEST_CHECK_OK(ctx, vfs_backend_stat(&backend, string_view_from_cstr(TEST_VFS_ARCH_PATH_HERO), &stat));
    TEST_CHECK_TRUE(ctx, stat.exists);
    TEST_CHECK_FALSE(ctx, stat.is_writable);

    TEST_CHECK_OK(
        ctx, vfs_backend_read_all(
                 &backend, string_view_from_cstr(TEST_VFS_ARCH_PATH_HERO), ctx->allocator, &file_bytes, &file_size));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts((const char *)file_bytes, file_size), string_view_from_cstr(TEST_VFS_ARCH_DATA_HERO));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, file_bytes, file_size));

    TEST_CHECK_OK(
        ctx, vfs_backend_open_stream(
                 &backend, string_view_from_cstr(TEST_VFS_ARCH_PATH_LEVEL), ctx->allocator, &stream));
    TEST_CHECK_OK(ctx, vfs_stream_read(&stream, stream_buf, sizeof(stream_buf), &stream_read));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(stream_buf, stream_read), string_view_from_cstr(TEST_VFS_ARCH_DATA_LEVEL));
    TEST_CHECK_OK(ctx, vfs_stream_close(&stream));

    TEST_CHECK_OK(ctx, vfs_backend_archive_destroy(arch));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, blob, blob_size));
}

static void test_corrupt_payload_readonly_and_oom(TestCaseContext *ctx)
{
    VfsArchiveBuildEntry entry = {
        string_view_from_cstr(TEST_VFS_ARCH_PATH_HERO), str_span(TEST_VFS_ARCH_DATA_HERO), TEST_VFS_ARCH_TICKS};
    uint8_t *blob = NULL;
    size_t blob_size = SIZE_ZERO;
    ByteSpan blob_span = {0};
    VfsBackendArchive *arch = NULL;
    VfsBackend backend = {0};

    TEST_CHECK_OK(ctx, vfs_archive_pack_to_buffer(ctx->allocator, &entry, SIZE_ONE, &blob, &blob_size));
    blob_span = byte_span_from_parts(blob, blob_size);

    fixture_memory_run_oom_sweep(ctx, archive_backend_oom_op, &blob_span, FIXTURE_OOM_DEFAULT_MAX_CALLS);

    TEST_CHECK_OK(ctx, vfs_backend_archive_create_from_bytes(ctx->allocator, blob_span, false, &arch));
    backend = vfs_backend_archive_as_backend(arch);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_write_atomic(&backend, string_view_from_cstr(TEST_VFS_ARCH_PATH_HERO), str_span(TEST_VFS_ARCH_DATA_HERO)),
        ENGINE_RESULT_ERR_VFS_IO_FAILURE);
    TEST_CHECK_RESULT(
        ctx, vfs_backend_stat(&backend, string_view_from_cstr(TEST_VFS_ARCH_PATH_MISSING), &(VfsEntryStat){0}),
        ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_OK(ctx, vfs_backend_archive_destroy(arch));

    blob[blob_size - SIZE_ONE] ^= TEST_VFS_ARCH_XOR_CORRUPT;
    TEST_CHECK_RESULT(
        ctx, vfs_backend_archive_create_from_bytes(ctx->allocator, byte_span_from_parts(blob, blob_size), false, &arch),
        ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, blob, blob_size));
}

static const TestCaseDesc k_vfs_arch_cases[] = {
    {TEST_CASE_VFS_ARCH_MOUNT_READ_AND_STREAM, test_mount_archive_read_stat_and_stream},
    {TEST_CASE_VFS_ARCH_CORRUPT_PAYLOAD_READONLY_AND_OOM, test_corrupt_payload_readonly_and_oom}};

void test_vfs_backend_archive_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VFS_ARCH_SUITE_NAME;
    suite.cases = k_vfs_arch_cases;
    suite.case_count = sizeof(k_vfs_arch_cases) / sizeof(k_vfs_arch_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
