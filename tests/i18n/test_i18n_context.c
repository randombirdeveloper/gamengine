#include "i18n/test_i18n_context.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_context.h"
#include "i18n/test_i18n_context_defs.h"
#include "vfs/vfs_backend_mock.h"

static ByteSpan cstr_bytes(const char *cstr)
{
    StringView v = string_view_from_cstr(cstr);
    return byte_span_from_parts((const uint8_t *)v.bytes, v.length_bytes);
}

static void mount_test_locales(TestCaseContext *ctx, VfsContext *out_vfs, bool supplemental)
{
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, out_vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, true, &mock));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_I18N_CTX_MAN_FILE), cstr_bytes(supplemental ? TEST_I18N_CTX_MANIFEST TEST_I18N_CTX_EXTRA_FIELDS : TEST_I18N_CTX_MANIFEST), TEST_I18N_CTX_TICKS));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_I18N_CTX_EN_FILE), cstr_bytes(TEST_I18N_CTX_EN_LOC), TEST_I18N_CTX_TICKS));
    TEST_CHECK_OK(
        ctx, vfs_backend_mock_put_file(
                 mock, string_view_from_cstr(TEST_I18N_CTX_TR_FILE), cstr_bytes(TEST_I18N_CTX_TR_LOC), TEST_I18N_CTX_TICKS));
    if (supplemental) {
        TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr(TEST_I18N_CTX_EXTRA_FILE),
            cstr_bytes(TEST_I18N_CTX_EXTRA_CONTENT), TEST_I18N_CTX_TICKS));
    }
    TEST_CHECK_OK(
        ctx, vfs_context_mount(
                 out_vfs, string_view_from_cstr(TEST_I18N_CTX_SCHEME),
                 TEST_I18N_CTX_PRIO, vfs_backend_mock_as_backend(mock), true));
}

static EngineResult i18n_ctx_oom_op(Allocator *failing_alloc, void *user_data)
{
    const VfsContext *vfs = (const VfsContext *)user_data;
    I18nContext *i18n = NULL;
    EngineResult st = i18n_context_create_from_vfs(
        failing_alloc, vfs, string_view_from_cstr(TEST_I18N_CTX_MAN_URI),
        string_view_from_cstr(TEST_I18N_CTX_TAG_TR), &i18n);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return i18n_context_destroy(i18n);
}

static void test_hot_switch_fallback_chain_and_plural_format(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    I18nContext *i18n = NULL;
    StringId only_en_id = U32_ZERO;
    StringView resolved = {0};
    char *formatted = NULL;
    size_t fmt_len = SIZE_ZERO;
    uint32_t gen_before = U32_ZERO;

    mount_test_locales(ctx, &vfs, false);
    TEST_CHECK_OK(
        ctx, i18n_context_create_from_vfs(
                 ctx->allocator, &vfs, string_view_from_cstr(TEST_I18N_CTX_MAN_URI),
                 string_view_from_cstr(TEST_I18N_CTX_TAG_TR), &i18n));

    TEST_CHECK_OK(ctx, i18n_intern_key(i18n, string_view_from_cstr(TEST_I18N_CTX_KEY_ONLY_EN), &only_en_id));
    TEST_CHECK_OK(ctx, i18n_get_text(i18n, only_en_id, &resolved));
    TEST_CHECK_STR_VIEW_EQ(ctx, resolved, string_view_from_cstr(TEST_I18N_CTX_EXP_FALLBACK));
    TEST_CHECK_U64_EQ(ctx, i18n_missing_translation_count(i18n), U64_ONE);

    TEST_CHECK_OK(
        ctx, i18n_format_plural(
                 i18n, ctx->allocator, string_view_from_cstr(TEST_I18N_CTX_KEY_COINS),
                 TEST_I18N_CTX_CNT_ZERO, NULL, SIZE_ZERO, &formatted, &fmt_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(formatted, fmt_len), string_view_from_cstr(TEST_I18N_CTX_EXP_TR_ZERO));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, formatted, fmt_len));

    gen_before = i18n_locale_generation(i18n);
    TEST_CHECK_OK(ctx, i18n_set_active_locale(i18n, string_view_from_cstr(TEST_I18N_CTX_TAG_EN)));
    TEST_CHECK_TRUE(ctx, i18n_locale_generation(i18n) > gen_before);

    TEST_CHECK_OK(
        ctx, i18n_format_plural(
                 i18n, ctx->allocator, string_view_from_cstr(TEST_I18N_CTX_KEY_COINS),
                 TEST_I18N_CTX_CNT_FIVE, NULL, SIZE_ZERO, &formatted, &fmt_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(formatted, fmt_len), string_view_from_cstr(TEST_I18N_CTX_EXP_EN_FIVE));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, formatted, fmt_len));

    TEST_CHECK_OK(ctx, i18n_context_destroy(i18n));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_missing_locale_missing_key_and_oom(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    I18nContext *i18n = NULL;
    StringView resolved = {0};

    mount_test_locales(ctx, &vfs, false);
    TEST_CHECK_RESULT(
        ctx, i18n_context_create_from_vfs(
                 ctx->allocator, &vfs, string_view_from_cstr(TEST_I18N_CTX_MAN_URI),
                 string_view_from_cstr(TEST_I18N_CTX_TAG_BAD), &i18n),
        ENGINE_RESULT_ERR_I18N_LOCALE_NOT_LOADED);

    TEST_CHECK_OK(
        ctx, i18n_context_create_from_vfs(
                 ctx->allocator, &vfs, string_view_from_cstr(TEST_I18N_CTX_MAN_URI),
                 string_view_empty(), &i18n));
    TEST_CHECK_RESULT(
        ctx, i18n_get_text_by_key(i18n, string_view_from_cstr(TEST_I18N_CTX_KEY_ABSENT), &resolved),
        ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(
        ctx, i18n_set_active_locale(i18n, string_view_from_cstr(TEST_I18N_CTX_TAG_BAD)),
        ENGINE_RESULT_ERR_I18N_LOCALE_NOT_LOADED);
    TEST_CHECK_OK(ctx, i18n_context_destroy(i18n));

    fixture_memory_run_oom_sweep(ctx, i18n_ctx_oom_op, &vfs, TEST_I18N_CTX_OOM_CAP);
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_supplemental(TestCaseContext *ctx)
{
    VfsContext vfs = CORE_ZERO_INIT;
    mount_test_locales(ctx, &vfs, true);
    I18nContext *context = NULL;
    TEST_CHECK_OK(ctx, i18n_context_create_from_vfs(ctx->allocator, &vfs, string_view_from_cstr(TEST_I18N_CTX_MAN_URI),
        string_view_from_cstr(TEST_I18N_CTX_TAG_TR), &context));
    StringView value = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, i18n_get_text_by_key(context, string_view_from_cstr(TEST_I18N_CTX_EXTRA_KEY), &value));
    TEST_CHECK_TRUE(ctx, string_view_equals_cstr(value, TEST_I18N_CTX_EXTRA_VALUE));
    TEST_CHECK_OK(ctx, i18n_context_destroy(context));
    fixture_memory_run_oom_sweep(ctx, i18n_ctx_oom_op, &vfs, TEST_I18N_CTX_OOM_CAP);
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static const TestCaseDesc k_i18n_ctx_cases[] = {
    {TEST_I18N_CTX_EXTRA_CASE, test_supplemental},
    {TEST_CASE_I18N_CTX_SWITCH_FALLBACK_AND_PLURAL, test_hot_switch_fallback_chain_and_plural_format},
    {TEST_CASE_I18N_CTX_MISSING_LOCALE_AND_OOM, test_missing_locale_missing_key_and_oom}};

void test_i18n_context_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_I18N_CTX_SUITE_NAME;
    suite.cases = k_i18n_ctx_cases;
    suite.case_count = sizeof(k_i18n_ctx_cases) / sizeof(k_i18n_ctx_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
