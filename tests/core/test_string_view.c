#include "core/test_string_view.h"
#include "core/core_defs.h"
#include "core/string_view.h"
#include "core/test_string_view_defs.h"
#include "framework/test_assertions.h"

static void test_construction_and_equality(TestCaseContext *ctx)
{
    StringView empty_view = string_view_empty();
    StringView null_cstr_view = string_view_from_cstr(NULL);
    StringView null_parts_view = string_view_from_parts(NULL, TEST_SV_LEN_FIVE);
    StringView alpha = string_view_from_cstr(TEST_SV_SAMPLE_ALPHA);
    StringView beta = string_view_from_cstr(TEST_SV_SAMPLE_BETA);
    StringView prefix = string_view_from_cstr(TEST_SV_PREFIX);
    StringView suffix = string_view_from_cstr(TEST_SV_SUFFIX);

    TEST_CHECK_TRUE(ctx, string_view_is_empty(empty_view));
    TEST_CHECK_TRUE(ctx, string_view_is_empty(null_cstr_view));
    TEST_CHECK_TRUE(ctx, string_view_is_empty(null_parts_view));
    TEST_CHECK_TRUE(ctx, string_view_equals(empty_view, null_cstr_view));

    TEST_CHECK_SIZE_EQ(ctx, alpha.length_bytes, TEST_SV_LEN_TWENTY);
    TEST_CHECK_TRUE(ctx, string_view_equals(alpha, string_view_from_parts(TEST_SV_SAMPLE_ALPHA, TEST_SV_LEN_TWENTY)));
    TEST_CHECK_TRUE(ctx, string_view_equals_cstr(alpha, TEST_SV_SAMPLE_ALPHA));
    TEST_CHECK_FALSE(ctx, string_view_equals_cstr(alpha, TEST_SV_SAMPLE_BETA));
    TEST_CHECK_FALSE(ctx, string_view_equals(alpha, beta));
    TEST_CHECK_FALSE(ctx, string_view_equals(alpha, prefix));

    TEST_CHECK_TRUE(ctx, string_view_starts_with(alpha, prefix));
    TEST_CHECK_FALSE(ctx, string_view_starts_with(prefix, alpha));
    TEST_CHECK_TRUE(ctx, string_view_ends_with(alpha, suffix));
    TEST_CHECK_FALSE(ctx, string_view_ends_with(beta, suffix));
    TEST_CHECK_FALSE(ctx, string_view_ends_with(suffix, alpha));
}

static void test_slice_and_bounds(TestCaseContext *ctx)
{
    StringView alpha = string_view_from_cstr(TEST_SV_SAMPLE_ALPHA);
    StringView expected_mid = string_view_from_cstr(TEST_SV_MIDDLE);
    StringView sub = {0};

    TEST_CHECK_OK(ctx, string_view_slice(alpha, TEST_SV_OFFSET_SEVEN, TEST_SV_LEN_EIGHT, &sub));
    TEST_CHECK_STR_VIEW_EQ(ctx, sub, expected_mid);

    TEST_CHECK_OK(ctx, string_view_slice(alpha, alpha.length_bytes, SIZE_ZERO, &sub));
    TEST_CHECK_TRUE(ctx, string_view_is_empty(sub));

    TEST_CHECK_RESULT(
        ctx,
        string_view_slice(alpha, TEST_SV_OFFSET_SEVEN, TEST_SV_LEN_TWENTY, &sub),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx,
        string_view_slice(alpha, alpha.length_bytes + SIZE_ONE, SIZE_ZERO, &sub),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx,
        string_view_slice(alpha, SIZE_ONE, SIZE_MAX, &sub),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx,
        string_view_slice(alpha, SIZE_ZERO, SIZE_ONE, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_trim_and_find_byte(TestCaseContext *ctx)
{
    StringView padded = string_view_from_cstr(TEST_SV_PADDED);
    StringView expected = string_view_from_cstr(TEST_SV_TRIMMED);
    StringView all_ws = string_view_from_cstr(TEST_SV_ALL_WS);
    StringView alpha = string_view_from_cstr(TEST_SV_SAMPLE_ALPHA);
    size_t found_idx = SIZE_ZERO;

    TEST_CHECK_STR_VIEW_EQ(ctx, string_view_trim_ascii_whitespace(padded), expected);
    TEST_CHECK_TRUE(ctx, string_view_is_empty(string_view_trim_ascii_whitespace(all_ws)));
    TEST_CHECK_TRUE(ctx, string_view_is_empty(string_view_trim_ascii_whitespace(string_view_empty())));

    TEST_CHECK_OK(ctx, string_view_find_byte(alpha, TEST_SV_CHAR_DOT, &found_idx));
    TEST_CHECK_SIZE_EQ(ctx, found_idx, TEST_SV_EXPECTED_DOT_INDEX);
    TEST_CHECK_RESULT(
        ctx,
        string_view_find_byte(alpha, TEST_SV_CHAR_MISSING, &found_idx),
        ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(
        ctx,
        string_view_find_byte(alpha, TEST_SV_CHAR_DOT, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_byte_span_conversions(TestCaseContext *ctx)
{
    const uint8_t raw_bytes[TEST_SV_RAW_LEN] = {TEST_SV_RAW_BYTE_A, TEST_SV_RAW_BYTE_B, TEST_SV_RAW_BYTE_C};
    ByteSpan empty_span = byte_span_empty();
    ByteSpan null_span = byte_span_from_parts(NULL, TEST_SV_RAW_LEN);
    ByteSpan valid_span = byte_span_from_parts(raw_bytes, TEST_SV_RAW_LEN);
    StringView text = string_view_from_cstr(TEST_SV_TRIMMED);
    ByteSpan from_sv = byte_span_from_string_view(text);

    TEST_CHECK_NULL(ctx, empty_span.bytes);
    TEST_CHECK_SIZE_EQ(ctx, empty_span.length_bytes, SIZE_ZERO);
    TEST_CHECK_NULL(ctx, null_span.bytes);
    TEST_CHECK_SIZE_EQ(ctx, null_span.length_bytes, SIZE_ZERO);
    TEST_CHECK_NOT_NULL(ctx, valid_span.bytes);
    TEST_CHECK_SIZE_EQ(ctx, valid_span.length_bytes, TEST_SV_RAW_LEN);
    TEST_CHECK_SIZE_EQ(ctx, from_sv.length_bytes, text.length_bytes);
}

static const TestCaseDesc k_string_view_cases[] = {
    {TEST_CASE_SV_CONSTRUCTION_AND_EQUALITY, test_construction_and_equality},
    {TEST_CASE_SV_SLICE_AND_BOUNDS, test_slice_and_bounds},
    {TEST_CASE_SV_TRIM_AND_FIND, test_trim_and_find_byte},
    {TEST_CASE_SV_BYTE_SPAN, test_byte_span_conversions}
};

void test_string_view_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_STRING_VIEW_SUITE_NAME;
    suite.cases = k_string_view_cases;
    suite.case_count = sizeof(k_string_view_cases) / sizeof(k_string_view_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
