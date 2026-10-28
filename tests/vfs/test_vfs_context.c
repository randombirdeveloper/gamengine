#include "vfs/test_vfs_context.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "vfs/test_vfs_context_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

static ByteSpan cstr_span(const char *cstr)
{
    StringView view = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)view.bytes, view.length_bytes);
}

static EngineResult vfs_context_oom_op(Allocator *failing_alloc, void *user_data)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    EngineResult st = vfs_context_create(failing_alloc, &vfs);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = vfs_backend_mock_create(failing_alloc, false, &mock);
    if (st != ENGINE_RESULT_OK) {
        engine_result_ignore(vfs_context_destroy(&vfs));
        return st;
    }
    st = vfs_context_mount(
        &vfs, string_view_from_cstr(TEST_VFS_CTX_SCHEME_USER),
        TEST_VFS_CTX_PRIO_LOW, vfs_backend_mock_as_backend(mock), true);
    if (st == ENGINE_RESULT_OK) {
        st = vfs_context_write_atomic(
            &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_USER_SAVE), cstr_span(TEST_VFS_CTX_PAYLOAD_SAVE));
    }
    engine_result_ignore(vfs_context_destroy(&vfs));
    return st;
}

static void test_overlay_priority_read_stream_and_atomic_write(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *base_mock = NULL;
    VfsBackendMock *overlay_mock = NULL;
    VfsBackendMock *user_mock = NULL;
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    VfsEntryStat stat = {0};

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &base_mock));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &overlay_mock));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &user_mock));

    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 base_mock, string_view_from_cstr(TEST_VFS_CTX_REL_INPUT),
                 cstr_span(TEST_VFS_CTX_PAYLOAD_BASE), TEST_VFS_CTX_TICKS_BASE));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 base_mock, string_view_from_cstr(TEST_VFS_CTX_REL_DEFAULTS),
                 cstr_span(TEST_VFS_CTX_PAYLOAD_BASE), TEST_VFS_CTX_TICKS_BASE));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 overlay_mock, string_view_from_cstr(TEST_VFS_CTX_REL_INPUT),
                 cstr_span(TEST_VFS_CTX_PAYLOAD_OVERLAY), TEST_VFS_CTX_TICKS_OVERLAY));

    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_SCHEME_CFG),
                 TEST_VFS_CTX_PRIO_LOW, vfs_backend_mock_as_backend(base_mock), true));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_SCHEME_CFG),
                 TEST_VFS_CTX_PRIO_HIGH, vfs_backend_mock_as_backend(overlay_mock), true));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_SCHEME_USER),
                 TEST_VFS_CTX_PRIO_LOW, vfs_backend_mock_as_backend(user_mock), true));

    TEST_CHECK_OK(ctx, vfs_context_stat(&vfs, string_view_from_cstr(TEST_VFS_CTX_URI_CFG), &stat));
    TEST_CHECK_U64_EQ(ctx, stat.modified_timestamp_ticks, TEST_VFS_CTX_TICKS_OVERLAY);

    TEST_CHECK_OK(
        ctx, vfs_context_read_entire_file(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_CFG), ctx->allocator, &bytes, &size));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts((const char *)bytes, size), string_view_from_cstr(TEST_VFS_CTX_PAYLOAD_OVERLAY));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, bytes, size));

    TEST_CHECK_OK(
        ctx, vfs_context_read_entire_file(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_BASE_ONLY), ctx->allocator, &bytes, &size));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts((const char *)bytes, size), string_view_from_cstr(TEST_VFS_CTX_PAYLOAD_BASE));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, bytes, size));

    TEST_CHECK_OK(
        ctx, vfs_context_write_atomic(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_USER_SAVE), cstr_span(TEST_VFS_CTX_PAYLOAD_SAVE)));
    TEST_CHECK_OK(
        ctx, vfs_context_read_entire_file(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_USER_SAVE), ctx->allocator, &bytes, &size));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts((const char *)bytes, size), string_view_from_cstr(TEST_VFS_CTX_PAYLOAD_SAVE));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, bytes, size));

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_missing_mounts_readonly_traversal_and_oom(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *ro_mock = NULL;
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &ro_mock));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_SCHEME_CFG),
                 TEST_VFS_CTX_PRIO_LOW, vfs_backend_mock_as_backend(ro_mock), true));

    TEST_CHECK_RESULT(
        ctx, vfs_context_read_entire_file(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_UNMOUNTED), ctx->allocator, &bytes, &size),
        ENGINE_RESULT_ERR_VFS_MOUNT_NOT_FOUND);
    TEST_CHECK_RESULT(
        ctx, vfs_context_read_entire_file(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_TRAVERSAL), ctx->allocator, &bytes, &size),
        ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED);
    TEST_CHECK_RESULT(
        ctx, vfs_context_write_atomic(
                 &vfs, string_view_from_cstr(TEST_VFS_CTX_URI_CFG), cstr_span(TEST_VFS_CTX_PAYLOAD_SAVE)),
        ENGINE_RESULT_ERR_VFS_IO_FAILURE);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
    fixture_memory_run_oom_sweep(ctx, vfs_context_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_vfs_context_cases[] = {
    {TEST_CASE_VFS_CTX_OVERLAY_PRIORITY_AND_WRITE, test_overlay_priority_read_stream_and_atomic_write},
    {TEST_CASE_VFS_CTX_ERRORS_TRAVERSAL_AND_OOM, test_missing_mounts_readonly_traversal_and_oom}};

void test_vfs_context_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VFS_CTX_SUITE_NAME;
    suite.cases = k_vfs_context_cases;
    suite.case_count = sizeof(k_vfs_context_cases) / sizeof(k_vfs_context_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
