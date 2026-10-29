#include "assets/test_asset_manifest.h"
#include <string.h>
#include "assets/asset_manifest.h"
#include "assets/test_asset_manifest_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"

static void test_manifest_parse_text_and_lookup(TestCaseContext *ctx)
{
    AssetManifest manifest;
    EngineResult res = asset_manifest_create(ctx->allocator, TEST_MANIFEST_INITIAL_CAP, &manifest);
    TEST_CHECK_OK(ctx, res);

    StringView text = string_view_from_cstr(TEST_MANIFEST_SAMPLE_TEXT);
    res = asset_manifest_parse_text(ctx->allocator, text, &manifest);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)manifest.count, TEST_MANIFEST_EXPECTED_COUNT);

    const AssetManifestRecord *rec_hero = NULL;
    res = asset_manifest_find_by_name(&manifest, string_view_from_cstr(TEST_MANIFEST_NAME_HERO), &rec_hero);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, rec_hero);
    TEST_CHECK_U32_EQ(ctx, rec_hero->asset_type, ASSET_TYPE_RAW_BINARY);

    const AssetManifestRecord *rec_coin = NULL;
    res = asset_manifest_find_by_name(&manifest, string_view_from_cstr(TEST_MANIFEST_NAME_COIN), &rec_coin);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, rec_coin);
    TEST_CHECK_U32_EQ(ctx, rec_coin->asset_type, ASSET_TYPE_AUDIO_WAV);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)rec_coin->dependency_count, TEST_MANIFEST_EXPECTED_DEPS);

    const AssetManifestRecord *rec_ghost = NULL;
    res = asset_manifest_find_by_name(&manifest, string_view_from_cstr(TEST_MANIFEST_NAME_NONEXISTENT), &rec_ghost);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_NOT_FOUND);

    res = asset_manifest_destroy(&manifest);
    TEST_CHECK_OK(ctx, res);
}

static void test_manifest_invalid_args_and_oom(TestCaseContext *ctx)
{
    AssetManifest manifest;
    TEST_CHECK_RESULT(ctx, asset_manifest_create(NULL, 1U, &manifest), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_manifest_create(ctx->allocator, 1U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_manifest_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_manifest_add_record(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_manifest_find_by_id(NULL, 0U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, asset_manifest_find_by_name(NULL, string_view_from_cstr(""), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FailingAllocator failer;
    Allocator *fail_alloc = NULL;
    TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, 1U, false, &fail_alloc));
    EngineResult fail_res = asset_manifest_create(fail_alloc, TEST_MANIFEST_INITIAL_CAP, &manifest);
    TEST_CHECK_RESULT(ctx, fail_res, ENGINE_RESULT_ERR_OUT_OF_MEMORY);
}

static const TestCaseDesc MANIFEST_TEST_CASES[] = {
    { TEST_MANIFEST_CASE_PARSE, test_manifest_parse_text_and_lookup },
    { TEST_MANIFEST_CASE_OOM, test_manifest_invalid_args_and_oom }
};

void test_asset_manifest_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MANIFEST_SUITE_NAME;
    suite.cases = MANIFEST_TEST_CASES;
    suite.case_count = sizeof(MANIFEST_TEST_CASES) / sizeof(MANIFEST_TEST_CASES[0]);
    test_runner_register_suite(runner, &suite);
}
