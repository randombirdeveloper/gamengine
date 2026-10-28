#include "i18n/test_i18n_plural.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_defs.h"
#include "i18n/i18n_plural.h"
#include "i18n/test_i18n_plural_defs.h"

static void test_parse_rules_and_cldr_categories(TestCaseContext *ctx)
{
    I18nPluralRule rule = I18N_PLURAL_RULE_ONE_OTHER;

    TEST_CHECK_OK(ctx, i18n_plural_parse_rule(string_view_from_cstr(I18N_PLURAL_NAME_ONE_OTHER), &rule));
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_1) == I18N_PLURAL_CATEGORY_ONE);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_0) == I18N_PLURAL_CATEGORY_OTHER);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_5) == I18N_PLURAL_CATEGORY_OTHER);

    TEST_CHECK_OK(ctx, i18n_plural_parse_rule(string_view_from_cstr(I18N_PLURAL_NAME_TURKISH), &rule));
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_1) == I18N_PLURAL_CATEGORY_ONE);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_2) == I18N_PLURAL_CATEGORY_OTHER);

    TEST_CHECK_OK(ctx, i18n_plural_parse_rule(string_view_from_cstr(I18N_PLURAL_NAME_SLAVIC), &rule));
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_1) == I18N_PLURAL_CATEGORY_ONE);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_21) == I18N_PLURAL_CATEGORY_ONE);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_11) == I18N_PLURAL_CATEGORY_MANY);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_3) == I18N_PLURAL_CATEGORY_FEW);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_5) == I18N_PLURAL_CATEGORY_MANY);

    TEST_CHECK_OK(ctx, i18n_plural_parse_rule(string_view_from_cstr(I18N_PLURAL_NAME_ARABIC), &rule));
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_0) == I18N_PLURAL_CATEGORY_ZERO);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_1) == I18N_PLURAL_CATEGORY_ONE);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_3) == I18N_PLURAL_CATEGORY_FEW);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_11) == I18N_PLURAL_CATEGORY_MANY);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(rule, TEST_PLURAL_CNT_100) == I18N_PLURAL_CATEGORY_OTHER);

    TEST_CHECK_STR_VIEW_EQ(
        ctx, i18n_plural_category_suffix(I18N_PLURAL_CATEGORY_FEW), string_view_from_cstr(I18N_PLURAL_SUFFIX_FEW));
}

static void test_negative_int64_min_and_invalid_rules(TestCaseContext *ctx)
{
    I18nPluralRule rule = I18N_PLURAL_RULE_ONE_OTHER;

    TEST_CHECK_TRUE(ctx, i18n_plural_select(I18N_PLURAL_RULE_ONE_OTHER, TEST_PLURAL_CNT_NEG1) == I18N_PLURAL_CATEGORY_ONE);
    TEST_CHECK_TRUE(ctx, i18n_plural_select(I18N_PLURAL_RULE_ONE_OTHER, INT64_MIN) == I18N_PLURAL_CATEGORY_OTHER);

    TEST_CHECK_RESULT(
        ctx, i18n_plural_parse_rule(string_view_from_cstr(TEST_PLURAL_RULE_BAD), &rule),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(
        ctx, i18n_plural_parse_rule(string_view_empty(), &rule),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_plural_cases[] = {
    {TEST_CASE_PLURAL_PARSE_AND_CATEGORIES, test_parse_rules_and_cldr_categories},
    {TEST_CASE_PLURAL_NEGATIVE_LIMITS_AND_ERRORS, test_negative_int64_min_and_invalid_rules}};

void test_i18n_plural_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PLURAL_SUITE_NAME;
    suite.cases = k_plural_cases;
    suite.case_count = sizeof(k_plural_cases) / sizeof(k_plural_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
