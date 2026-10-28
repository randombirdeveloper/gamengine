#include "i18n/test_i18n_catalog.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_catalog.h"
#include "i18n/test_i18n_catalog_defs.h"

static EngineResult catalog_oom_op(Allocator *failing_alloc, void *user_data)
{
    I18nCatalog *cat = NULL;
    EngineResult st = i18n_catalog_create(failing_alloc, NULL, &cat);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = i18n_catalog_parse_text(cat, string_view_from_cstr(TEST_CAT_LOC_TR));
    engine_result_ignore(i18n_catalog_destroy(cat));
    return st;
}

static void test_parse_lookup_by_id_and_verify_parity(TestCaseContext *ctx)
{
    I18nCatalog *cat_en = NULL;
    I18nCatalog *cat_tr = NULL;
    StringId start_id = U32_ZERO;
    StringView found = {0};

    TEST_CHECK_OK(ctx, i18n_catalog_create(ctx->allocator, NULL, &cat_en));
    TEST_CHECK_OK(ctx, i18n_catalog_create(ctx->allocator, NULL, &cat_tr));
    TEST_CHECK_OK(ctx, i18n_catalog_parse_text(cat_en, string_view_from_cstr(TEST_CAT_LOC_EN)));
    TEST_CHECK_OK(ctx, i18n_catalog_parse_text(cat_tr, string_view_from_cstr(TEST_CAT_LOC_TR)));

    TEST_CHECK_OK(ctx, i18n_catalog_intern_key(cat_tr, string_view_from_cstr(TEST_CAT_KEY_START), &start_id));
    TEST_CHECK_OK(ctx, i18n_catalog_find_by_id(cat_tr, start_id, &found));
    TEST_CHECK_STR_VIEW_EQ(ctx, found, string_view_from_cstr(TEST_CAT_EXP_TR_START));

    TEST_CHECK_OK(ctx, i18n_catalog_verify_parity(cat_en, cat_tr));

    TEST_CHECK_OK(ctx, i18n_catalog_destroy(cat_tr));
    TEST_CHECK_OK(ctx, i18n_catalog_destroy(cat_en));
}

static void test_parity_mismatch_non_string_and_oom(TestCaseContext *ctx)
{
    I18nCatalog *cat_en = NULL;
    I18nCatalog *cat_bad = NULL;

    TEST_CHECK_OK(ctx, i18n_catalog_create(ctx->allocator, NULL, &cat_en));
    TEST_CHECK_OK(ctx, i18n_catalog_create(ctx->allocator, NULL, &cat_bad));
    TEST_CHECK_OK(ctx, i18n_catalog_parse_text(cat_en, string_view_from_cstr(TEST_CAT_LOC_EN)));
    TEST_CHECK_OK(ctx, i18n_catalog_parse_text(cat_bad, string_view_from_cstr(TEST_CAT_LOC_BAD_TOKEN)));

    TEST_CHECK_RESULT(
        ctx, i18n_catalog_verify_parity(cat_en, cat_bad), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(
        ctx, i18n_catalog_parse_text(cat_bad, string_view_from_cstr(TEST_CAT_LOC_NON_STRING)),
        ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);

    TEST_CHECK_OK(ctx, i18n_catalog_destroy(cat_bad));
    TEST_CHECK_OK(ctx, i18n_catalog_destroy(cat_en));

    fixture_memory_run_oom_sweep(ctx, catalog_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_cat_cases[] = {
    {TEST_CASE_CAT_LOAD_LOOKUP_AND_PARITY, test_parse_lookup_by_id_and_verify_parity},
    {TEST_CASE_CAT_PARITY_FAILURE_SYNTAX_AND_OOM, test_parity_mismatch_non_string_and_oom}};

void test_i18n_catalog_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CAT_SUITE_NAME;
    suite.cases = k_cat_cases;
    suite.case_count = sizeof(k_cat_cases) / sizeof(k_cat_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
