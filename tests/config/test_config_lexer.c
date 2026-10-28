#include "config/test_config_lexer.h"
#include "config/config_lexer.h"
#include "config/test_config_lexer_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult lexer_unescape_oom_op(Allocator *failing_alloc, void *user_data)
{
    char *out_str = NULL;
    size_t out_len = SIZE_ZERO;
    EngineResult st = config_lexer_unescape_string(
        failing_alloc, string_view_from_cstr(TEST_CFG_LEX_RAW_ESCAPED), &out_str, &out_len);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return allocator_free(failing_alloc, out_str, out_len);
}

static void test_tokenize_all_kinds_and_unescape(TestCaseContext *ctx)
{
    ConfigLexer lx = {0};
    ConfigToken tok = {0};
    char *unesc = NULL;
    size_t unesc_len = SIZE_ZERO;

    TEST_CHECK_OK(ctx, config_lexer_init(&lx, string_view_from_cstr(TEST_CFG_LEX_SAMPLE)));
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_TRUE(ctx, tok.kind == CONFIG_TOKEN_LBRACKET);
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_TRUE(ctx, tok.kind == CONFIG_TOKEN_IDENTIFIER);
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_TRUE(ctx, tok.kind == CONFIG_TOKEN_RBRACKET);
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_TRUE(ctx, tok.kind == CONFIG_TOKEN_NEWLINE);

    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_TRUE(ctx, tok.kind == CONFIG_TOKEN_BOOL && tok.bool_value);

    TEST_CHECK_OK(
        ctx, config_lexer_unescape_string(
                 ctx->allocator, string_view_from_cstr(TEST_CFG_LEX_RAW_ESCAPED), &unesc, &unesc_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(unesc, unesc_len), string_view_from_cstr(TEST_CFG_LEX_UNESCAPED_EXP));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, unesc, unesc_len));

    TEST_CHECK_OK(ctx, config_lexer_unescape_string(ctx->allocator, string_view_empty(), &unesc, &unesc_len));
    TEST_CHECK_NULL(ctx, unesc);
    TEST_CHECK_SIZE_EQ(ctx, unesc_len, SIZE_ZERO);
}

static void test_syntax_errors_malformed_utf8_and_oom(TestCaseContext *ctx)
{
    ConfigLexer lx = {0};
    ConfigToken tok = {0};
    char *unesc = NULL;
    size_t unesc_len = SIZE_ZERO;
    uint8_t bad_utf8[TEST_CFG_LEX_BAD_UTF8_LEN] = {TEST_CFG_LEX_BAD_UTF8_B0, TEST_CFG_LEX_BAD_UTF8_B1};

    TEST_CHECK_RESULT(
        ctx, config_lexer_init(&lx, string_view_from_parts((const char *)bad_utf8, sizeof(bad_utf8))),
        ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);

    TEST_CHECK_OK(ctx, config_lexer_init(&lx, string_view_from_cstr(TEST_CFG_LEX_BAD_UNCLOSED)));
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_OK(ctx, config_lexer_next_token(&lx, &tok));
    TEST_CHECK_RESULT(ctx, config_lexer_next_token(&lx, &tok), ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);

    TEST_CHECK_OK(ctx, config_lexer_init(&lx, string_view_from_cstr(TEST_CFG_LEX_BAD_TOKEN)));
    TEST_CHECK_RESULT(ctx, config_lexer_next_token(&lx, &tok), ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);

    TEST_CHECK_RESULT(
        ctx, config_lexer_unescape_string(
                 ctx->allocator, string_view_from_cstr(TEST_CFG_LEX_BAD_ESCAPE), &unesc, &unesc_len),
        ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);

    fixture_memory_run_oom_sweep(ctx, lexer_unescape_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_cfg_lexer_cases[] = {
    {TEST_CASE_CFG_LEX_TOKENS_AND_UNESCAPE, test_tokenize_all_kinds_and_unescape},
    {TEST_CASE_CFG_LEX_ERRORS_UTF8_AND_OOM, test_syntax_errors_malformed_utf8_and_oom}};

void test_config_lexer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CFG_LEX_SUITE_NAME;
    suite.cases = k_cfg_lexer_cases;
    suite.case_count = sizeof(k_cfg_lexer_cases) / sizeof(k_cfg_lexer_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
