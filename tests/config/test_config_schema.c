#include "config/test_config_schema.h"
#include "config/config_defs.h"
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "config/test_config_schema_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"

static void test_validate_required_optional_and_bounds(TestCaseContext *ctx)
{
    ConfigStore *store = NULL;
    const ConfigFieldSchema schema[] = {
        {TEST_CFG_SCHEMA_KEY_RATE, CONFIG_VALUE_TYPE_INT64, true, TEST_CFG_SCHEMA_RATE_MIN, TEST_CFG_SCHEMA_RATE_MAX},
        {TEST_CFG_SCHEMA_KEY_GAIN, CONFIG_VALUE_TYPE_FLOAT64, true, TEST_CFG_SCHEMA_GAIN_MIN, TEST_CFG_SCHEMA_GAIN_MAX},
        {TEST_CFG_SCHEMA_KEY_POS, CONFIG_VALUE_TYPE_VEC3, true, TEST_CFG_SCHEMA_POS_MIN, TEST_CFG_SCHEMA_POS_MAX},
        {TEST_CFG_SCHEMA_KEY_OPT, CONFIG_VALUE_TYPE_STRING, false, CONFIG_SCHEMA_ZERO_BOUND, CONFIG_SCHEMA_ZERO_BOUND}};

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
    TEST_CHECK_OK(ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_SCHEMA_DOC_VALID)));
    TEST_CHECK_OK(
        ctx, config_schema_validate_section(store, schema, sizeof(schema) / sizeof(schema[INDEX_FIRST])));
    TEST_CHECK_OK(ctx, config_store_destroy(store));
}

static void test_missing_required_type_mismatch_and_out_of_range(TestCaseContext *ctx)
{
    ConfigStore *store = NULL;
    StringView failed_key = {0};
    const ConfigFieldSchema range_schema[] = {
        {TEST_CFG_SCHEMA_KEY_RATE, CONFIG_VALUE_TYPE_INT64, true, TEST_CFG_SCHEMA_RATE_MIN, TEST_CFG_SCHEMA_RATE_MAX},
        {TEST_CFG_SCHEMA_KEY_GAIN, CONFIG_VALUE_TYPE_FLOAT64, true, TEST_CFG_SCHEMA_GAIN_MIN, TEST_CFG_SCHEMA_GAIN_MAX}};
    const ConfigFieldSchema missing_schema[] = {
        {TEST_CFG_SCHEMA_KEY_MISSING_REQ, CONFIG_VALUE_TYPE_INT64, true, TEST_CFG_SCHEMA_GAIN_MIN, TEST_CFG_SCHEMA_RATE_MAX}};
    const ConfigFieldSchema inverted_bounds_schema[] = {
        {TEST_CFG_SCHEMA_KEY_RATE, CONFIG_VALUE_TYPE_INT64, true, TEST_CFG_SCHEMA_RATE_MAX, TEST_CFG_SCHEMA_RATE_MIN}};

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
    TEST_CHECK_OK(ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_SCHEMA_DOC_OUT_OF_RANGE)));
    TEST_CHECK_RESULT(
        ctx,
        config_schema_validate_ex(
            store, range_schema, sizeof(range_schema) / sizeof(range_schema[INDEX_FIRST]), &failed_key),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_STR_VIEW_EQ(ctx, failed_key, string_view_from_cstr(TEST_CFG_SCHEMA_KEY_GAIN));

    TEST_CHECK_RESULT(
        ctx, config_schema_validate_ex(store, missing_schema, SIZE_ONE, &failed_key),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_STR_VIEW_EQ(ctx, failed_key, string_view_from_cstr(TEST_CFG_SCHEMA_KEY_MISSING_REQ));

    TEST_CHECK_RESULT(
        ctx, config_schema_validate_section(store, inverted_bounds_schema, SIZE_ONE),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, config_store_destroy(store));

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
    TEST_CHECK_OK(ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_CFG_SCHEMA_DOC_WRONG_TYPE)));
    TEST_CHECK_RESULT(
        ctx, config_schema_validate_ex(store, range_schema, SIZE_ONE, &failed_key),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_STR_VIEW_EQ(ctx, failed_key, string_view_from_cstr(TEST_CFG_SCHEMA_KEY_RATE));
    TEST_CHECK_OK(ctx, config_store_destroy(store));
}

static const TestCaseDesc k_cfg_schema_cases[] = {
    {TEST_CASE_CFG_SCHEMA_VALID_AND_OPTIONAL, test_validate_required_optional_and_bounds},
    {TEST_CASE_CFG_SCHEMA_VIOLATIONS, test_missing_required_type_mismatch_and_out_of_range}};

void test_config_schema_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CFG_SCHEMA_SUITE_NAME;
    suite.cases = k_cfg_schema_cases;
    suite.case_count = sizeof(k_cfg_schema_cases) / sizeof(k_cfg_schema_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
