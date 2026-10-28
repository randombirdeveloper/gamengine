#include "core/test_engine_result.h"
#include "core/core_defs.h"
#include "core/engine_result.h"
#include "core/engine_result_defs.h"
#include "core/string_view.h"
#include "core/test_engine_result_defs.h"
#include "framework/test_assertions.h"

static void test_ok_and_error_predicates(TestCaseContext *ctx)
{
    int code = (int)ENGINE_RESULT_ERR_INVALID_ARGUMENT;

    TEST_CHECK_TRUE(ctx, engine_result_is_ok(ENGINE_RESULT_OK));
    TEST_CHECK_FALSE(ctx, engine_result_is_error(ENGINE_RESULT_OK));

    for (code = (int)ENGINE_RESULT_ERR_INVALID_ARGUMENT; code < (int)ENGINE_RESULT_COUNT; code += (int)COUNT_ONE) {
        EngineResult err_code = (EngineResult)code;
        TEST_CHECK_FALSE(ctx, engine_result_is_ok(err_code));
        TEST_CHECK_TRUE(ctx, engine_result_is_error(err_code));
    }

    TEST_CHECK_FALSE(ctx, engine_result_is_ok((EngineResult)TEST_RESULT_INVALID_HIGH_CODE));
    TEST_CHECK_TRUE(ctx, engine_result_is_error((EngineResult)TEST_RESULT_INVALID_HIGH_CODE));
}

static void test_locale_key_mapping(TestCaseContext *ctx)
{
    int code = (int)ENGINE_RESULT_OK;
    StringView expected_prefix = string_view_from_cstr(TEST_RESULT_LOCALE_PREFIX);

    TEST_CHECK_CSTR_EQ(ctx, engine_result_to_locale_key(ENGINE_RESULT_OK), ENGINE_RESULT_LOCALE_KEY_OK);
    TEST_CHECK_CSTR_EQ(
        ctx,
        engine_result_to_locale_key(ENGINE_RESULT_ERR_OUT_OF_MEMORY),
        ENGINE_RESULT_LOCALE_KEY_OUT_OF_MEMORY);

    for (code = (int)ENGINE_RESULT_OK; code < (int)ENGINE_RESULT_COUNT; code += (int)COUNT_ONE) {
        const char *key = engine_result_to_locale_key((EngineResult)code);
        StringView key_view = string_view_from_cstr(key);
        TEST_CHECK_NOT_NULL(ctx, key);
        TEST_CHECK_FALSE(ctx, string_view_is_empty(key_view));
        TEST_CHECK_TRUE(ctx, string_view_starts_with(key_view, expected_prefix));
    }

    TEST_CHECK_CSTR_EQ(
        ctx,
        engine_result_to_locale_key((EngineResult)ENGINE_RESULT_COUNT),
        ENGINE_RESULT_LOCALE_KEY_UNKNOWN);
    TEST_CHECK_CSTR_EQ(
        ctx,
        engine_result_to_locale_key((EngineResult)TEST_RESULT_INVALID_HIGH_CODE),
        ENGINE_RESULT_LOCALE_KEY_UNKNOWN);
    TEST_CHECK_CSTR_EQ(
        ctx,
        engine_result_to_locale_key((EngineResult)TEST_RESULT_INVALID_NEGATIVE_CODE),
        ENGINE_RESULT_LOCALE_KEY_UNKNOWN);
}

static const TestCaseDesc k_engine_result_cases[] = {
    {TEST_CASE_RESULT_OK_AND_ERROR_PREDICATES, test_ok_and_error_predicates},
    {TEST_CASE_RESULT_LOCALE_KEY_TABLE, test_locale_key_mapping}
};

void test_engine_result_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ENGINE_RESULT_SUITE_NAME;
    suite.cases = k_engine_result_cases;
    suite.case_count = sizeof(k_engine_result_cases) / sizeof(k_engine_result_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
