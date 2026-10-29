#include "assets/test_loader_raw_binary.h"
#include <string.h>
#include "assets/loader_raw_binary.h"
#include "assets/test_loader_raw_binary_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"

static void test_raw_binary_load_and_unload(TestCaseContext *ctx)
{
    uint8_t payload[TEST_RAW_LEN];
    memset(payload, TEST_RAW_BYTE_VAL, sizeof(payload));

    AssetLoaderVTable vtable;
    TEST_CHECK_OK(ctx, loader_raw_binary_create_vtable(&vtable));
    TEST_CHECK_U32_EQ(ctx, vtable.asset_type, ASSET_TYPE_RAW_BINARY);
    TEST_CHECK_TRUE(ctx, vtable.can_hot_reload());

    void *data = NULL;
    TEST_CHECK_OK(ctx, vtable.load_from_bytes(ctx->allocator, payload, sizeof(payload), &data));
    TEST_CHECK_NOT_NULL(ctx, data);

    AssetRawBinary *raw = (AssetRawBinary *)data;
    TEST_CHECK_U32_EQ(ctx, (uint32_t)raw->byte_count, TEST_RAW_LEN);
    TEST_CHECK_NOT_NULL(ctx, raw->bytes);
    TEST_CHECK_U32_EQ(ctx, raw->bytes[0], TEST_RAW_BYTE_VAL);

    TEST_CHECK_OK(ctx, vtable.unload_resource(ctx->allocator, data));
}

static void test_raw_binary_guards_and_oom(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, loader_raw_binary_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    void *data = NULL;
    uint8_t dummy = 0U;
    TEST_CHECK_RESULT(ctx, loader_raw_binary_load(NULL, &dummy, 1U, &data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_raw_binary_load(ctx->allocator, NULL, 1U, &data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_raw_binary_load(ctx->allocator, &dummy, 1U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, loader_raw_binary_unload(NULL, &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_raw_binary_unload(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FailingAllocator failer;
    Allocator *fail_alloc = NULL;
    TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, 1U, false, &fail_alloc));
    EngineResult fail_res = loader_raw_binary_load(fail_alloc, &dummy, 1U, &data);
    TEST_CHECK_RESULT(ctx, fail_res, ENGINE_RESULT_ERR_OUT_OF_MEMORY);
}

static const TestCaseDesc RAW_TEST_CASES[] = {
    { TEST_RAW_CASE_NOMINAL, test_raw_binary_load_and_unload },
    { TEST_RAW_CASE_GUARDS, test_raw_binary_guards_and_oom }
};

void test_loader_raw_binary_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RAW_SUITE_NAME;
    suite.cases = RAW_TEST_CASES;
    suite.case_count = sizeof(RAW_TEST_CASES) / sizeof(RAW_TEST_CASES[0]);
    test_runner_register_suite(runner, &suite);
}
