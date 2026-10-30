#include "assets/test_asset_cooker.h"
#include <string.h>
#include "assets/asset_cooker.h"
#include "assets/test_asset_cooker_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_asset_cooker_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    AssetCooker cooker = {0};
    TEST_CHECK_OK(ctx, asset_cooker_init(&cooker, tracked));

    const char *data1 = TEST_ASSET_COOKER_DATA_1;
    const char *data2 = TEST_ASSET_COOKER_DATA_2;

    TEST_CHECK_OK(ctx, asset_cooker_add_entry(
        &cooker,
        string_view_from_cstr(TEST_ASSET_COOKER_PATH_1),
        (const uint8_t *)data1,
        strlen(data1)));

    TEST_CHECK_OK(ctx, asset_cooker_add_entry(
        &cooker,
        string_view_from_cstr(TEST_ASSET_COOKER_PATH_2),
        (const uint8_t *)data2,
        strlen(data2)));

    TEST_CHECK_SIZE_EQ(ctx, cooker.entry_count, 2U);

    uint8_t *blob = NULL;
    size_t blob_size = 0;
    TEST_CHECK_OK(ctx, asset_cooker_pack(&cooker, tracked, &blob, &blob_size));
    TEST_CHECK_TRUE(ctx, blob != NULL);
    TEST_CHECK_TRUE(ctx, blob_size > 0);

    VfsArchiveHeaderDisk header = {0};
    size_t dir_bytes = 0;
    ByteSpan blob_span = { blob, blob_size };
    TEST_CHECK_OK(ctx, vfs_archive_validate_header(blob_span, &header, &dir_bytes));
    TEST_CHECK_U32_EQ(ctx, header.entry_count, 2U);

    TEST_CHECK_OK(ctx, allocator_free(tracked, blob, blob_size));
    TEST_CHECK_OK(ctx, asset_cooker_cleanup(&cooker));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_asset_cooker_guards_and_capacity(TestCaseContext *ctx)
{
    AssetCooker cooker = {0};
    uint8_t *blob = NULL;
    size_t blob_size = 0;

    TEST_CHECK_RESULT(ctx, asset_cooker_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_cooker_init(&cooker, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, asset_cooker_init(&cooker, ctx->allocator));
    TEST_CHECK_RESULT(ctx, asset_cooker_pack(&cooker, ctx->allocator, &blob, &blob_size), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    StringView null_view = { NULL, 0 };
    TEST_CHECK_RESULT(ctx, asset_cooker_add_entry(&cooker, null_view, (const uint8_t *)"a", 1), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, asset_cooker_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, asset_cooker_cleanup(&cooker));
}

static void test_asset_cooker_oom_sweep(TestCaseContext *ctx)
{
    const char *data1 = TEST_ASSET_COOKER_DATA_1;

    for (size_t fail_idx = 1; fail_idx <= 4; ++fail_idx) {
        FailingAllocator failing = {0};
        Allocator *failing_alloc = NULL;
        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;

        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
        TEST_CHECK_OK(ctx, failing_allocator_init(&failing, tracked, fail_idx, false, &failing_alloc));

        AssetCooker cooker = {0};
        TEST_CHECK_OK(ctx, asset_cooker_init(&cooker, failing_alloc));
        TEST_CHECK_OK(ctx, asset_cooker_add_entry(
            &cooker,
            string_view_from_cstr(TEST_ASSET_COOKER_PATH_1),
            (const uint8_t *)data1,
            strlen(data1)));

        uint8_t *blob = NULL;
        size_t blob_size = 0;
        EngineResult res = asset_cooker_pack(&cooker, failing_alloc, &blob, &blob_size);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, allocator_free(failing_alloc, blob, blob_size));
        }

        TEST_CHECK_OK(ctx, asset_cooker_cleanup(&cooker));
        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }
}

static const TestCaseDesc ASSET_COOKER_CASES[] = {
    { TEST_ASSET_COOKER_CASE_NOMINAL, test_asset_cooker_nominal_and_leak },
    { TEST_ASSET_COOKER_CASE_GUARDS, test_asset_cooker_guards_and_capacity },
    { TEST_ASSET_COOKER_CASE_OOM, test_asset_cooker_oom_sweep }
};

void test_asset_cooker_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ASSET_COOKER_SUITE_NAME;
    suite.cases = ASSET_COOKER_CASES;
    suite.case_count = sizeof(ASSET_COOKER_CASES) / sizeof(ASSET_COOKER_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
