#include "vfs/test_vfs_archive_format.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "vfs/test_vfs_archive_format_defs.h"
#include "vfs/vfs_archive_format.h"

static ByteSpan as_span(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static EngineResult archive_format_oom_op(Allocator *failing_alloc, void *user_data)
{
    VfsArchiveBuildEntry entries[] = {
        {string_view_from_cstr(TEST_VFS_PAK_PATH_A), as_span(TEST_VFS_PAK_BODY_A), TEST_VFS_PAK_TICKS},
        {string_view_from_cstr(TEST_VFS_PAK_PATH_B), as_span(TEST_VFS_PAK_BODY_B), TEST_VFS_PAK_TICKS}};
    uint8_t *blob = NULL;
    size_t blob_size = SIZE_ZERO;
    EngineResult st = vfs_archive_pack_to_buffer(
        failing_alloc, entries, sizeof(entries) / sizeof(entries[INDEX_FIRST]), &blob, &blob_size);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return allocator_free(failing_alloc, blob, blob_size);
}

static void test_pack_and_validate_header_nominal(TestCaseContext *ctx)
{
    VfsArchiveBuildEntry entries[] = {
        {string_view_from_cstr(TEST_VFS_PAK_PATH_A), as_span(TEST_VFS_PAK_BODY_A), TEST_VFS_PAK_TICKS},
        {string_view_from_cstr(TEST_VFS_PAK_PATH_B), as_span(TEST_VFS_PAK_BODY_B), TEST_VFS_PAK_TICKS}};
    uint8_t *blob = NULL;
    size_t blob_size = SIZE_ZERO;
    VfsArchiveHeaderDisk header = {0};
    size_t dir_bytes = SIZE_ZERO;

    TEST_CHECK_OK(
        ctx, vfs_archive_pack_to_buffer(
                 ctx->allocator, entries, sizeof(entries) / sizeof(entries[INDEX_FIRST]), &blob, &blob_size));
    TEST_CHECK_NOT_NULL(ctx, blob);
    TEST_CHECK_OK(ctx, vfs_archive_validate_header(byte_span_from_parts(blob, blob_size), &header, &dir_bytes));
    TEST_CHECK_U32_EQ(ctx, header.entry_count, TEST_VFS_PAK_EXPECTED_ENTRIES);
    TEST_CHECK_SIZE_EQ(ctx, dir_bytes, sizeof(VfsArchiveEntryDisk) * (size_t)TEST_VFS_PAK_EXPECTED_ENTRIES);
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, blob, blob_size));
}

static void test_corrupt_magic_crc_truncation_and_oom(TestCaseContext *ctx)
{
    VfsArchiveBuildEntry entry = {
        string_view_from_cstr(TEST_VFS_PAK_PATH_A), as_span(TEST_VFS_PAK_BODY_A), TEST_VFS_PAK_TICKS};
    uint8_t *blob = NULL;
    size_t blob_size = SIZE_ZERO;
    VfsArchiveHeaderDisk header = {0};
    size_t dir_bytes = SIZE_ZERO;

    TEST_CHECK_OK(ctx, vfs_archive_pack_to_buffer(ctx->allocator, &entry, SIZE_ONE, &blob, &blob_size));

    TEST_CHECK_RESULT(
        ctx, vfs_archive_validate_header(byte_span_from_parts(blob, TEST_VFS_PAK_TINY_TRUNC_BYTES), &header, &dir_bytes),
        ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    blob[sizeof(VfsArchiveHeaderDisk)] ^= TEST_VFS_PAK_FLIP_MASK;
    TEST_CHECK_RESULT(
        ctx, vfs_archive_validate_header(byte_span_from_parts(blob, blob_size), &header, &dir_bytes),
        ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    blob[sizeof(VfsArchiveHeaderDisk)] ^= TEST_VFS_PAK_FLIP_MASK;

    blob[INDEX_FIRST] ^= TEST_VFS_PAK_FLIP_MASK;
    TEST_CHECK_RESULT(
        ctx, vfs_archive_validate_header(byte_span_from_parts(blob, blob_size), &header, &dir_bytes),
        ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, blob, blob_size));
    fixture_memory_run_oom_sweep(ctx, archive_format_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_vfs_pak_fmt_cases[] = {
    {TEST_CASE_VFS_PAK_FMT_PACK_AND_VALIDATE, test_pack_and_validate_header_nominal},
    {TEST_CASE_VFS_PAK_FMT_CORRUPT_AND_OOM, test_corrupt_magic_crc_truncation_and_oom}};

void test_vfs_archive_format_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VFS_PAK_FMT_SUITE_NAME;
    suite.cases = k_vfs_pak_fmt_cases;
    suite.case_count = sizeof(k_vfs_pak_fmt_cases) / sizeof(k_vfs_pak_fmt_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
