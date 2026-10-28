#include "i18n/test_i18n_formatter.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_formatter.h"
#include "i18n/test_i18n_formatter_defs.h"

static EngineResult formatter_oom_op(Allocator *failing_alloc, void *user_data)
{
    I18nFormatParam params[] = {
        {string_view_from_cstr(TEST_FMT_PARAM_KEY), string_view_from_cstr(TEST_FMT_VAL_KEY)},
        {string_view_from_cstr(TEST_FMT_PARAM_TARGET), string_view_from_cstr(TEST_FMT_VAL_TARGET_TR)}};
    char *out_str = NULL;
    size_t out_len = SIZE_ZERO;
    EngineResult st = i18n_formatter_format(
        failing_alloc, string_view_from_cstr(TEST_FMT_TMPL_TR),
        params, sizeof(params) / sizeof(params[INDEX_FIRST]), &out_str, &out_len);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return allocator_free(failing_alloc, out_str, out_len);
}

static void test_reorder_tokens_escaped_braces_and_extract(TestCaseContext *ctx)
{
    I18nFormatParam en_params[] = {
        {string_view_from_cstr(TEST_FMT_PARAM_KEY), string_view_from_cstr(TEST_FMT_VAL_KEY)},
        {string_view_from_cstr(TEST_FMT_PARAM_TARGET), string_view_from_cstr(TEST_FMT_VAL_TARGET_EN)}};
    I18nFormatParam tr_params[] = {
        {string_view_from_cstr(TEST_FMT_PARAM_KEY), string_view_from_cstr(TEST_FMT_VAL_KEY)},
        {string_view_from_cstr(TEST_FMT_PARAM_TARGET), string_view_from_cstr(TEST_FMT_VAL_TARGET_TR)}};
    char *formatted = NULL;
    size_t length = SIZE_ZERO;
    StringView tokens[TEST_FMT_MAX_TOK] = {0};
    size_t tok_count = SIZE_ZERO;

    TEST_CHECK_OK(
        ctx, i18n_formatter_format(
                 ctx->allocator, string_view_from_cstr(TEST_FMT_TMPL_EN),
                 en_params, sizeof(en_params) / sizeof(en_params[INDEX_FIRST]), &formatted, &length));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(formatted, length), string_view_from_cstr(TEST_FMT_EXP_EN));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, formatted, length));

    TEST_CHECK_OK(
        ctx, i18n_formatter_format(
                 ctx->allocator, string_view_from_cstr(TEST_FMT_TMPL_TR),
                 tr_params, sizeof(tr_params) / sizeof(tr_params[INDEX_FIRST]), &formatted, &length));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(formatted, length), string_view_from_cstr(TEST_FMT_EXP_TR));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, formatted, length));

    TEST_CHECK_OK(
        ctx, i18n_formatter_extract_tokens(
                 string_view_from_cstr(TEST_FMT_TMPL_TR), tokens, TEST_FMT_MAX_TOK, &tok_count));
    TEST_CHECK_SIZE_EQ(ctx, tok_count, TEST_FMT_EXP_TOK_COUNT);
}

static void test_unclosed_braces_missing_param_and_oom(TestCaseContext *ctx)
{
    I18nFormatParam partial_param = {
        string_view_from_cstr(TEST_FMT_PARAM_KEY), string_view_from_cstr(TEST_FMT_VAL_KEY)};
    char *formatted = NULL;
    size_t length = SIZE_ZERO;

    TEST_CHECK_RESULT(
        ctx, i18n_formatter_format(
                 ctx->allocator, string_view_from_cstr(TEST_FMT_BAD_UNCLOSED),
                 &partial_param, SIZE_ONE, &formatted, &length),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, i18n_formatter_format(
                 ctx->allocator, string_view_from_cstr(TEST_FMT_BAD_EMPTY),
                 &partial_param, SIZE_ONE, &formatted, &length),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, i18n_formatter_format(
                 ctx->allocator, string_view_from_cstr(TEST_FMT_BAD_STRAY_CLOSE),
                 &partial_param, SIZE_ONE, &formatted, &length),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, i18n_formatter_format(
                 ctx->allocator, string_view_from_cstr(TEST_FMT_TMPL_EN),
                 &partial_param, SIZE_ONE, &formatted, &length),
        ENGINE_RESULT_ERR_NOT_FOUND);

    fixture_memory_run_oom_sweep(ctx, formatter_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_fmt_cases[] = {
    {TEST_CASE_FMT_REORDER_ESCAPES_AND_EXTRACT, test_reorder_tokens_escaped_braces_and_extract},
    {TEST_CASE_FMT_MALFORMED_MISSING_AND_OOM, test_unclosed_braces_missing_param_and_oom}};

void test_i18n_formatter_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FMT_SUITE_NAME;
    suite.cases = k_fmt_cases;
    suite.case_count = sizeof(k_fmt_cases) / sizeof(k_fmt_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
