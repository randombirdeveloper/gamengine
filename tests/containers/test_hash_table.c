#include "containers/test_hash_table.h"
#include "containers/hash_table.h"
#include "containers/test_hash_table_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult hash_table_oom_operation(Allocator *failing_alloc, void *user_data)
{
    HashTable table = {0};
    size_t idx = INDEX_FIRST;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = hash_table_create(failing_alloc, SIZE_ONE, &table);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (idx = INDEX_FIRST; idx < TEST_HT_OOM_COUNT; idx += INDEX_STEP) {
        uint64_t key = ((uint64_t)idx + U64_ONE) * TEST_HT_KEY_STRIDE;
        status = hash_table_insert_or_assign(&table, key, (uint64_t)idx, NULL);
        if (status != ENGINE_RESULT_OK) {
            EngineResult cleanup_status = hash_table_destroy(&table);
            (void)cleanup_status;
            return status;
        }
    }
    return hash_table_destroy(&table);
}

static void test_insert_rehash_and_overwrite(TestCaseContext *ctx)
{
    HashTable table = {0};
    size_t idx = INDEX_FIRST;
    bool was_inserted = false;
    uint64_t found_val = U64_ZERO;

    TEST_CHECK_OK(ctx, hash_table_create(ctx->allocator, SIZE_ZERO, &table));
    for (idx = INDEX_FIRST; idx < TEST_HT_BULK_COUNT; idx += INDEX_STEP) {
        uint64_t key = ((uint64_t)idx + U64_ONE) * TEST_HT_KEY_STRIDE;
        uint64_t val = (uint64_t)idx + TEST_HT_VAL_OFFSET;
        TEST_CHECK_OK(ctx, hash_table_insert_or_assign(&table, key, val, &was_inserted));
        TEST_CHECK_TRUE(ctx, was_inserted);
    }

    TEST_CHECK_SIZE_EQ(ctx, hash_table_count(&table), TEST_HT_BULK_COUNT);
    TEST_CHECK_TRUE(ctx, hash_table_bucket_capacity(&table) > TEST_HT_BULK_COUNT);

    TEST_CHECK_OK(
        ctx,
        hash_table_insert_or_assign(&table, TEST_HT_KEY_STRIDE, TEST_HT_OVERWRITE_VAL, &was_inserted));
    TEST_CHECK_FALSE(ctx, was_inserted);
    TEST_CHECK_OK(ctx, hash_table_find(&table, TEST_HT_KEY_STRIDE, &found_val));
    TEST_CHECK_U64_EQ(ctx, found_val, TEST_HT_OVERWRITE_VAL);

    for (idx = INDEX_SECOND; idx < TEST_HT_BULK_COUNT; idx += INDEX_STEP) {
        uint64_t key = ((uint64_t)idx + U64_ONE) * TEST_HT_KEY_STRIDE;
        TEST_CHECK_OK(ctx, hash_table_find(&table, key, &found_val));
        TEST_CHECK_U64_EQ(ctx, found_val, (uint64_t)idx + TEST_HT_VAL_OFFSET);
    }

    TEST_CHECK_FALSE(ctx, hash_table_contains(&table, TEST_HT_MISSING_KEY));
    TEST_CHECK_RESULT(ctx, hash_table_find(&table, TEST_HT_MISSING_KEY, &found_val), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_OK(ctx, hash_table_destroy(&table));
}

static void test_remove_backshift_and_oom(TestCaseContext *ctx)
{
    HashTable table = {0};
    size_t idx = INDEX_FIRST;
    uint64_t removed_val = U64_ZERO;

    TEST_CHECK_RESULT(ctx, hash_table_create(NULL, SIZE_ZERO, &table), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, hash_table_create(ctx->allocator, TEST_HT_BULK_COUNT, &table));

    for (idx = INDEX_FIRST; idx < TEST_HT_BULK_COUNT; idx += INDEX_STEP) {
        uint64_t key = ((uint64_t)idx + U64_ONE) * TEST_HT_KEY_STRIDE;
        TEST_CHECK_OK(ctx, hash_table_insert_or_assign(&table, key, (uint64_t)idx, NULL));
    }

    for (idx = INDEX_FIRST; idx < TEST_HT_BULK_COUNT; idx += TEST_HT_EVEN_DIVISOR) {
        uint64_t key = ((uint64_t)idx + U64_ONE) * TEST_HT_KEY_STRIDE;
        TEST_CHECK_OK(ctx, hash_table_remove(&table, key, &removed_val));
        TEST_CHECK_U64_EQ(ctx, removed_val, (uint64_t)idx);
    }

    for (idx = INDEX_FIRST; idx < TEST_HT_BULK_COUNT; idx += INDEX_STEP) {
        uint64_t key = ((uint64_t)idx + U64_ONE) * TEST_HT_KEY_STRIDE;
        bool is_even = (idx % TEST_HT_EVEN_DIVISOR) == SIZE_ZERO;
        TEST_CHECK_TRUE(ctx, hash_table_contains(&table, key) == (!is_even));
    }

    TEST_CHECK_RESULT(ctx, hash_table_remove(&table, TEST_HT_MISSING_KEY, NULL), ENGINE_RESULT_ERR_NOT_FOUND);
    hash_table_clear(&table);
    TEST_CHECK_SIZE_EQ(ctx, hash_table_count(&table), SIZE_ZERO);
    TEST_CHECK_OK(ctx, hash_table_destroy(&table));

    fixture_memory_run_oom_sweep(ctx, hash_table_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_hash_table_cases[] = {
    {TEST_CASE_HT_INSERT_REHASH_AND_OVERWRITE, test_insert_rehash_and_overwrite},
    {TEST_CASE_HT_REMOVE_BACKSHIFT_AND_OOM, test_remove_backshift_and_oom}
};

void test_hash_table_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_HASH_TABLE_SUITE_NAME;
    suite.cases = k_hash_table_cases;
    suite.case_count = sizeof(k_hash_table_cases) / sizeof(k_hash_table_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
