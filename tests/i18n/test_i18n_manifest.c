#include "i18n/test_i18n_manifest.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_manifest.h"
#include "i18n/test_i18n_manifest_defs.h"
#include "vfs/vfs_backend_mock.h"

static ByteSpan doc_span(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static EngineResult manifest_oom_op(Allocator *failing_alloc, void *user_data)
{
    const VfsContext *vfs = (const VfsContext *)user_data;
    I18nParsedManifest parsed = {0};
    return i18n_manifest_parse_vfs(
        failing_alloc, vfs, string_view_from_cstr(TEST_MAN_URI), &parsed);
}

static void test_parse_manifest_descriptors_and_ranges(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    I18nParsedManifest parsed = {0};
    size_t tr_idx = SIZE_ZERO;

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &mock));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_MAN_FILE), doc_span(TEST_MAN_VALID_DOC), TEST_MAN_TICKS));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_MAN_SCHEME), TEST_MAN_PRIO, vfs_backend_mock_as_backend(mock), true));

    TEST_CHECK_OK(
        ctx, i18n_manifest_parse_vfs(ctx->allocator, &vfs, string_view_from_cstr(TEST_MAN_URI), &parsed));
    TEST_CHECK_SIZE_EQ(ctx, parsed.locale_count, INDEX_SECOND + SIZE_ONE);
    TEST_CHECK_SIZE_EQ(ctx, parsed.primary_fallback_index, INDEX_FIRST);

    TEST_CHECK_OK(
        ctx, i18n_manifest_find_locale_index(
                 parsed.locales, parsed.locale_count, string_view_from_cstr(TEST_MAN_TAG_TR), &tr_idx));
    TEST_CHECK_TRUE(ctx, parsed.locales[tr_idx].uppercase_dotted_i_mode);
    TEST_CHECK_RESULT(
        ctx, i18n_manifest_find_locale_index(
                 parsed.locales, parsed.locale_count, string_view_from_cstr(TEST_MAN_TAG_MISSING), &tr_idx),
        ENGINE_RESULT_ERR_I18N_LOCALE_NOT_LOADED);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_invalid_manifest_schema_and_oom(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    I18nParsedManifest parsed = {0};

    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &mock));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_MAN_FILE), doc_span(TEST_MAN_VALID_DOC), TEST_MAN_TICKS));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_MAN_BAD_FILE), doc_span(TEST_MAN_BAD_DOC), TEST_MAN_TICKS));
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 &vfs, string_view_from_cstr(TEST_MAN_SCHEME), TEST_MAN_PRIO, vfs_backend_mock_as_backend(mock), true));

    TEST_CHECK_RESULT(
        ctx, i18n_manifest_parse_vfs(ctx->allocator, &vfs, string_view_from_cstr(TEST_MAN_BAD_URI), &parsed),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);

    fixture_memory_run_oom_sweep(ctx, manifest_oom_op, &vfs, FIXTURE_OOM_DEFAULT_MAX_CALLS);
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static const TestCaseDesc k_man_cases[] = {
    {TEST_CASE_MAN_PARSE_NOMINAL, test_parse_manifest_descriptors_and_ranges},
    {TEST_CASE_MAN_INVALID_SCHEMA_AND_OOM, test_invalid_manifest_schema_and_oom}};

void test_i18n_manifest_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MAN_SUITE_NAME;
    suite.cases = k_man_cases;
    suite.case_count = sizeof(k_man_cases) / sizeof(k_man_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
