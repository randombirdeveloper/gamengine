#include "assets/test_asset_loader_table.h"
#include <string.h>
#include "assets/asset_loader_table.h"
#include "assets/test_asset_loader_table_defs.h"
#include "framework/test_assertions.h"

static EngineResult dummy_load(Allocator *allocator, const uint8_t *bytes, size_t count, void **out_data)
{
    (void)allocator;
    (void)bytes;
    (void)count;
    *out_data = NULL;
    return ENGINE_RESULT_OK;
}

static EngineResult dummy_unload(Allocator *allocator, void *data)
{
    (void)allocator;
    (void)data;
    return ENGINE_RESULT_OK;
}

static bool dummy_hot_reload(void)
{
    return true;
}

static void test_loader_table_register_find_unload(TestCaseContext *ctx)
{
    AssetLoaderTable table;
    asset_loader_table_init(&table);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)table.count, 0U);

    AssetLoaderVTable vt_a = {
        .asset_type = TEST_LOADER_TABLE_TYPE_A,
        .load_from_bytes = dummy_load,
        .unload_resource = dummy_unload,
        .can_hot_reload = dummy_hot_reload
    };
    TEST_CHECK_OK(ctx, asset_loader_table_register(&table, &vt_a));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)table.count, 1U);

    const AssetLoaderVTable *found = NULL;
    TEST_CHECK_OK(ctx, asset_loader_table_find(&table, TEST_LOADER_TABLE_TYPE_A, &found));
    TEST_CHECK_NOT_NULL(ctx, found);
    TEST_CHECK_U32_EQ(ctx, found->asset_type, TEST_LOADER_TABLE_TYPE_A);

    TEST_CHECK_RESULT(ctx, asset_loader_table_find(&table, TEST_LOADER_TABLE_TYPE_UNKNOWN, &found), ENGINE_RESULT_ERR_NOT_FOUND);

    asset_loader_table_unload_resource(&table, ctx->allocator, TEST_LOADER_TABLE_TYPE_A, (void *)1);
}

static void test_loader_table_guards_and_capacity(TestCaseContext *ctx)
{
    asset_loader_table_init(NULL);
    TEST_CHECK_RESULT(ctx, asset_loader_table_register(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_loader_table_find(NULL, 0U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    AssetLoaderTable table;
    asset_loader_table_init(&table);

    AssetLoaderVTable vt = {
        .asset_type = 0U,
        .load_from_bytes = dummy_load,
        .unload_resource = dummy_unload,
        .can_hot_reload = dummy_hot_reload
    };

    for (size_t i = 0U; i < ASSET_MAX_LOADERS; ++i) {
        vt.asset_type = (AssetTypeId)(i + 1U);
        TEST_CHECK_OK(ctx, asset_loader_table_register(&table, &vt));
    }
    vt.asset_type = (AssetTypeId)(ASSET_MAX_LOADERS + 1U);
    TEST_CHECK_RESULT(ctx, asset_loader_table_register(&table, &vt), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static const TestCaseDesc TABLE_TEST_CASES[] = {
    { TEST_LOADER_TABLE_CASE_REGISTER, test_loader_table_register_find_unload },
    { TEST_LOADER_TABLE_CASE_GUARDS, test_loader_table_guards_and_capacity }
};

void test_asset_loader_table_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_TABLE_SUITE_NAME;
    suite.cases = TABLE_TEST_CASES;
    suite.case_count = sizeof(TABLE_TEST_CASES) / sizeof(TABLE_TEST_CASES[0]);
    test_runner_register_suite(runner, &suite);
}
