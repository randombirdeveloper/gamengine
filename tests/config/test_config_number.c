#include "config/test_config_number.h"
#include "config/config_number.h"
#include "config/test_config_number_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_defs.h"

static void test_parse_int64_float64_and_format_nominal(TestCaseContext *ctx)
{
    int64_t parsed_i64 = (int64_t)SIZE_ZERO;
    double parsed_f64 = TEST_DOUBLE_EPSILON;
    char fmt_buf[TEST_CFG_NUM_FMT_BUF] = {0};
    size_t fmt_len = SIZE_ZERO;

    TEST_CHECK_OK(ctx, config_parse_int64_view(string_view_from_cstr(TEST_CFG_NUM_STR_I64_MAX), &parsed_i64));
    TEST_CHECK_I64_EQ(ctx, parsed_i64, INT64_MAX);

    TEST_CHECK_OK(ctx, config_parse_int64_view(string_view_from_cstr(TEST_CFG_NUM_STR_I64_MIN), &parsed_i64));
    TEST_CHECK_I64_EQ(ctx, parsed_i64, INT64_MIN);

    TEST_CHECK_OK(ctx, config_parse_float64_view(string_view_from_cstr(TEST_CFG_NUM_STR_FLOAT), &parsed_f64));
    TEST_CHECK_DOUBLE_NEAR(ctx, parsed_f64, TEST_CFG_NUM_EXP_FLOAT, TEST_DOUBLE_EPSILON);

    TEST_CHECK_OK(ctx, config_parse_float64_view(string_view_from_cstr(TEST_CFG_NUM_STR_SCI), &parsed_f64));
    TEST_CHECK_DOUBLE_NEAR(ctx, parsed_f64, TEST_CFG_NUM_EXP_SCI, TEST_DOUBLE_EPSILON);

    TEST_CHECK_OK(ctx, config_format_int64(TEST_CFG_NUM_SAMPLE_NEG, fmt_buf, sizeof(fmt_buf), &fmt_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(fmt_buf, fmt_len), string_view_from_cstr(TEST_CFG_NUM_SAMPLE_NEG_STR));

    TEST_CHECK_OK(ctx, config_format_int64(INT64_MIN, fmt_buf, sizeof(fmt_buf), &fmt_len));
    TEST_CHECK_STR_VIEW_EQ(
        ctx, string_view_from_parts(fmt_buf, fmt_len), string_view_from_cstr(TEST_CFG_NUM_STR_I64_MIN));
}

static void test_int64_limits_overflow_and_malformed(TestCaseContext *ctx)
{
    int64_t parsed_i64 = (int64_t)SIZE_ZERO;
    double parsed_f64 = TEST_DOUBLE_EPSILON;
    char tiny_buf[TEST_CFG_NUM_TINY_BUF] = {0};
    size_t fmt_len = SIZE_ZERO;

    TEST_CHECK_RESULT(
        ctx, config_parse_int64_view(string_view_from_cstr(TEST_CFG_NUM_STR_I64_OVER), &parsed_i64),
        ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_RESULT(
        ctx, config_parse_int64_view(string_view_from_cstr(TEST_CFG_NUM_STR_I64_UNDER), &parsed_i64),
        ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_RESULT(
        ctx, config_parse_float64_view(string_view_from_cstr(TEST_CFG_NUM_STR_BIG_EXP), &parsed_f64),
        ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_RESULT(
        ctx, config_parse_int64_view(string_view_from_cstr(TEST_CFG_NUM_STR_BAD), &parsed_i64),
        ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);
    TEST_CHECK_RESULT(
        ctx, config_format_int64(TEST_CFG_NUM_SAMPLE_NEG, tiny_buf, sizeof(tiny_buf), &fmt_len),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static const TestCaseDesc k_cfg_number_cases[] = {
    {TEST_CASE_CFG_NUM_PARSE_AND_FORMAT, test_parse_int64_float64_and_format_nominal},
    {TEST_CASE_CFG_NUM_LIMITS_AND_OVERFLOW, test_int64_limits_overflow_and_malformed}};

void test_config_number_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CFG_NUM_SUITE_NAME;
    suite.cases = k_cfg_number_cases;
    suite.case_count = sizeof(k_cfg_number_cases) / sizeof(k_cfg_number_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
