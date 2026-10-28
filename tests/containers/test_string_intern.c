#include "containers/test_string_intern.h"
#include "containers/string_intern.h"
#include "containers/string_intern_defs.h"
#include "containers/test_string_intern_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult string_intern_oom_operation(Allocator *failing_alloc, void *user_data)
{
    StringInternTable table = {0};
    StringInternConfig cfg = {0};
    StringId id = STRING_ID_INVALID;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    cfg.initial_entry_capacity = TEST_SI_INIT_CAP;
    cfg.page_size_bytes = TEST_SI_TINY_PAGE_BYTES;

    status = string_intern_create(failing_alloc, &cfg, &table);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = string_intern_cstr(&table, TEST_SI_STR_A, &id);
    if (status == ENGINE_RESULT_OK) {
        status = string_intern_cstr(&table, TEST_SI_STR_B, &id);
    }
    if (status == ENGINE_RESULT_OK) {
        status = string_intern_cstr(&table, TEST_SI_STR_C, &id);
    }
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup_status = string_intern_destroy(&table);
        (void)cleanup_status;
        return status;
    }
    return string_intern_destroy(&table);
}

static void test_dedup_and_multi_page_growth(TestCaseContext *ctx)
{
    StringInternTable table = {0};
    StringInternConfig cfg = {0};
    StringView wrapped = string_view_from_cstr(TEST_SI_STR_A_WRAPPED);
    StringView sliced_a = {0};
    StringView resolved_view = {0};
    StringId id_a1 = STRING_ID_INVALID;
    StringId id_a2 = STRING_ID_INVALID;
    StringId id_b = STRING_ID_INVALID;
    StringId id_c = STRING_ID_INVALID;
    StringId id_d = STRING_ID_INVALID;
    StringId id_empty = STRING_ID_INVALID;

    cfg.initial_entry_capacity = SIZE_ONE;
    cfg.page_size_bytes = TEST_SI_TINY_PAGE_BYTES;

    TEST_CHECK_OK(ctx, string_intern_create(ctx->allocator, &cfg, &table));
    TEST_CHECK_OK(ctx, string_view_slice(wrapped, TEST_SI_SLICE_START, TEST_SI_SLICE_LEN, &sliced_a));

    TEST_CHECK_OK(ctx, string_intern_cstr(&table, TEST_SI_STR_A, &id_a1));
    TEST_CHECK_OK(ctx, string_intern_view(&table, sliced_a, &id_a2));
    TEST_CHECK_U32_EQ(ctx, id_a1, id_a2);

    TEST_CHECK_OK(ctx, string_intern_cstr(&table, TEST_SI_STR_B, &id_b));
    TEST_CHECK_OK(ctx, string_intern_cstr(&table, TEST_SI_STR_C, &id_c));
    TEST_CHECK_OK(ctx, string_intern_cstr(&table, TEST_SI_STR_D, &id_d));
    TEST_CHECK_OK(ctx, string_intern_cstr(&table, TEST_SI_STR_EMPTY, &id_empty));

    TEST_CHECK_SIZE_EQ(ctx, string_intern_count(&table), TEST_SI_EXPECTED_FIVE);
    TEST_CHECK_CSTR_EQ(ctx, string_intern_resolve_cstr(&table, id_a1), TEST_SI_STR_A);
    TEST_CHECK_CSTR_EQ(ctx, string_intern_resolve_cstr(&table, id_c), TEST_SI_STR_C);
    TEST_CHECK_CSTR_EQ(ctx, string_intern_resolve_cstr(&table, id_empty), TEST_SI_STR_EMPTY);

    TEST_CHECK_OK(ctx, string_intern_resolve_view(&table, id_b, &resolved_view));
    TEST_CHECK_STR_VIEW_EQ(ctx, resolved_view, string_view_from_cstr(TEST_SI_STR_B));

    TEST_CHECK_OK(ctx, string_intern_destroy(&table));
}

static void test_guards_and_oom(TestCaseContext *ctx)
{
    StringInternTable table = {0};
    StringInternConfig cfg = {0};
    StringId id = STRING_ID_INVALID;
    StringView view = {0};

    TEST_CHECK_RESULT(ctx, string_intern_create(NULL, &cfg, &table), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, string_intern_create(ctx->allocator, &cfg, &table));

    TEST_CHECK_RESULT(ctx, string_intern_cstr(&table, NULL, &id), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, string_intern_resolve_view(&table, STRING_ID_INVALID, &view), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, string_intern_resolve_view(&table, TEST_SI_UNKNOWN_ID, &view), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_NULL(ctx, string_intern_resolve_cstr(&table, STRING_ID_INVALID));
    TEST_CHECK_NULL(ctx, string_intern_resolve_cstr(&table, TEST_SI_UNKNOWN_ID));

    TEST_CHECK_OK(ctx, string_intern_destroy(&table));

    fixture_memory_run_oom_sweep(ctx, string_intern_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_string_intern_cases[] = {
    {TEST_CASE_SI_DEDUP_AND_MULTI_PAGE, test_dedup_and_multi_page_growth},
    {TEST_CASE_SI_GUARDS_AND_OOM, test_guards_and_oom}
};

void test_string_intern_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_STRING_INTERN_SUITE_NAME;
    suite.cases = k_string_intern_cases;
    suite.case_count = sizeof(k_string_intern_cases) / sizeof(k_string_intern_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
