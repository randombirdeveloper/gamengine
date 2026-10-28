#include "i18n/test_i18n_utf8.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_utf8.h"
#include "i18n/test_i18n_utf8_defs.h"

static EngineResult utf8_case_oom_op(Allocator *failing_alloc, void *user_data)
{
    char *out_bytes = NULL;
    size_t out_len = SIZE_ZERO;
    EngineResult st = i18n_utf8_transform_case(
        failing_alloc, string_view_from_cstr(TEST_UTF8_TR_LOWER_PHRASE), true, true, &out_bytes, &out_len);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    return allocator_free(failing_alloc, out_bytes, out_len);
}

static void test_decode_encode_count_and_turkish_case(TestCaseContext *ctx)
{
    size_t cp_count = SIZE_ZERO;
    char enc_buf[TEST_UTF8_ENC_BUF_BYTES] = {0};
    size_t enc_len = SIZE_ZERO;
    size_t offset = SIZE_ZERO;
    uint32_t decoded_cp = U32_ZERO;
    char *upper_tr = NULL;
    size_t upper_tr_len = SIZE_ZERO;
    char *lower_tr = NULL;
    size_t lower_tr_len = SIZE_ZERO;
    char *upper_en = NULL;
    size_t upper_en_len = SIZE_ZERO;

    TEST_CHECK_OK(ctx, i18n_utf8_validate(string_view_from_cstr(TEST_UTF8_TURKISH_ALPHABET)));
    TEST_CHECK_OK(
        ctx, i18n_utf8_count_codepoints(string_view_from_cstr(TEST_UTF8_TURKISH_ALPHABET), &cp_count));
    TEST_CHECK_SIZE_EQ(ctx, cp_count, TEST_UTF8_TURKISH_CP_COUNT);

    TEST_CHECK_OK(ctx, i18n_utf8_encode_codepoint(TEST_UTF8_CP_EURO, enc_buf, sizeof(enc_buf), &enc_len));
    TEST_CHECK_SIZE_EQ(ctx, enc_len, TEST_UTF8_LEN_EURO);
    TEST_CHECK_OK(ctx, i18n_utf8_encode_codepoint(TEST_UTF8_CP_GAMEPAD, enc_buf, sizeof(enc_buf), &enc_len));
    TEST_CHECK_SIZE_EQ(ctx, enc_len, TEST_UTF8_LEN_GAMEPAD);
    TEST_CHECK_OK(ctx, i18n_utf8_decode_next(string_view_from_parts(enc_buf, enc_len), &offset, &decoded_cp));
    TEST_CHECK_U32_EQ(ctx, decoded_cp, TEST_UTF8_CP_GAMEPAD);

    TEST_CHECK_OK(
        ctx, i18n_utf8_transform_case(
                 ctx->allocator, string_view_from_cstr(TEST_UTF8_TR_LOWER_PHRASE),
                 true, true, &upper_tr, &upper_tr_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(upper_tr, upper_tr_len), string_view_from_cstr(TEST_UTF8_TR_UPPER_PHRASE));

    TEST_CHECK_OK(
        ctx, i18n_utf8_transform_case(
                 ctx->allocator, string_view_from_parts(upper_tr, upper_tr_len),
                 false, true, &lower_tr, &lower_tr_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(lower_tr, lower_tr_len), string_view_from_cstr(TEST_UTF8_TR_LOWER_PHRASE));

    TEST_CHECK_OK(
        ctx, i18n_utf8_transform_case(
                 ctx->allocator, string_view_from_cstr(TEST_UTF8_EN_LOWER),
                 true, false, &upper_en, &upper_en_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(upper_en, upper_en_len), string_view_from_cstr(TEST_UTF8_EN_UPPER));

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, upper_tr, upper_tr_len));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, lower_tr, lower_tr_len));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, upper_en, upper_en_len));
}

static void test_reject_overlong_surrogate_truncated_and_oom(TestCaseContext *ctx)
{
    uint8_t overlong[] = {TEST_UTF8_BAD_OVERLONG_0, TEST_UTF8_BAD_OVERLONG_1};
    uint8_t surrogate[] = {TEST_UTF8_BAD_SURR_0, TEST_UTF8_BAD_SURR_1, TEST_UTF8_BAD_SURR_2};
    uint8_t high_byte[] = {TEST_UTF8_BAD_HIGH_0, TEST_UTF8_BAD_CONT, TEST_UTF8_BAD_CONT, TEST_UTF8_BAD_CONT};
    uint8_t truncated[] = {TEST_UTF8_BAD_TRUNC_0, TEST_UTF8_BAD_TRUNC_1};
    char enc_buf[TEST_UTF8_ENC_BUF_BYTES] = {0};
    size_t enc_len = SIZE_ZERO;

    TEST_CHECK_RESULT(
        ctx, i18n_utf8_validate(string_view_from_parts((const char *)overlong, sizeof(overlong))),
        ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
    TEST_CHECK_RESULT(
        ctx, i18n_utf8_validate(string_view_from_parts((const char *)surrogate, sizeof(surrogate))),
        ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
    TEST_CHECK_RESULT(
        ctx, i18n_utf8_validate(string_view_from_parts((const char *)high_byte, sizeof(high_byte))),
        ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
    TEST_CHECK_RESULT(
        ctx, i18n_utf8_validate(string_view_from_parts((const char *)truncated, sizeof(truncated))),
        ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);

    TEST_CHECK_RESULT(
        ctx, i18n_utf8_encode_codepoint(TEST_UTF8_CP_SURROGATE, enc_buf, sizeof(enc_buf), &enc_len),
        ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);
    TEST_CHECK_RESULT(
        ctx, i18n_utf8_encode_codepoint(TEST_UTF8_CP_TOO_HIGH, enc_buf, sizeof(enc_buf), &enc_len),
        ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED);

    fixture_memory_run_oom_sweep(ctx, utf8_case_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_utf8_cases[] = {
    {TEST_CASE_UTF8_DECODE_ENCODE_AND_TURKISH_CASE, test_decode_encode_count_and_turkish_case},
    {TEST_CASE_UTF8_REJECT_OVERLONG_SURROGATE_AND_OOM, test_reject_overlong_surrogate_truncated_and_oom}};

void test_i18n_utf8_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_UTF8_SUITE_NAME;
    suite.cases = k_utf8_cases;
    suite.case_count = sizeof(k_utf8_cases) / sizeof(k_utf8_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
