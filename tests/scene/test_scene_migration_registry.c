#include "scene/test_scene_migration_registry.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "scene/scene_migration_registry.h"
#include "scene/scene_migration_registry_defs.h"
#include "scene/test_scene_migration_registry_defs.h"

static void test_detect_versions(TestCaseContext *ctx)
{
    uint32_t ver = 0U;
    TEST_CHECK_OK(ctx, scene_migration_detect_version(
        TEST_SCENE_MIGRATION_V1_JSON, strlen(TEST_SCENE_MIGRATION_V1_JSON), &ver));
    TEST_CHECK_U32_EQ(ctx, ver, SCENE_SCHEMA_VERSION_1);

    TEST_CHECK_OK(ctx, scene_migration_detect_version(
        TEST_SCENE_MIGRATION_V2_JSON, strlen(TEST_SCENE_MIGRATION_V2_JSON), &ver));
    TEST_CHECK_U32_EQ(ctx, ver, SCENE_SCHEMA_VERSION_2);

    TEST_CHECK_OK(ctx, scene_migration_detect_version(
        TEST_SCENE_MIGRATION_V3_JSON, strlen(TEST_SCENE_MIGRATION_V3_JSON), &ver));
    TEST_CHECK_U32_EQ(ctx, ver, SCENE_SCHEMA_VERSION_3);
}

static void test_upgrade_v1_to_v3(TestCaseContext *ctx)
{
    char *out_json = NULL;
    size_t out_len = 0U;
    TEST_CHECK_OK(ctx, scene_migration_upgrade(
        TEST_SCENE_MIGRATION_V1_JSON, strlen(TEST_SCENE_MIGRATION_V1_JSON),
        ctx->allocator, &out_json, &out_len));
    TEST_CHECK_NOT_NULL(ctx, out_json);
    TEST_CHECK_TRUE(ctx, out_len > 0U);

    uint32_t ver = 0U;
    TEST_CHECK_OK(ctx, scene_migration_detect_version(out_json, out_len, &ver));
    TEST_CHECK_U32_EQ(ctx, ver, SCENE_SCHEMA_VERSION_3);

    engine_result_ignore(allocator_free(ctx->allocator, out_json, out_len + 1U));
}

static void test_upgrade_v2_to_v3(TestCaseContext *ctx)
{
    char *out_json = NULL;
    size_t out_len = 0U;
    TEST_CHECK_OK(ctx, scene_migration_upgrade(
        TEST_SCENE_MIGRATION_V2_JSON, strlen(TEST_SCENE_MIGRATION_V2_JSON),
        ctx->allocator, &out_json, &out_len));
    TEST_CHECK_NOT_NULL(ctx, out_json);

    uint32_t ver = 0U;
    TEST_CHECK_OK(ctx, scene_migration_detect_version(out_json, out_len, &ver));
    TEST_CHECK_U32_EQ(ctx, ver, SCENE_SCHEMA_VERSION_3);

    engine_result_ignore(allocator_free(ctx->allocator, out_json, out_len + 1U));
}

static void test_v3_remains_v3(TestCaseContext *ctx)
{
    char *out_json = NULL;
    size_t out_len = 0U;
    size_t in_len = strlen(TEST_SCENE_MIGRATION_V3_JSON);
    TEST_CHECK_OK(ctx, scene_migration_upgrade(
        TEST_SCENE_MIGRATION_V3_JSON, in_len,
        ctx->allocator, &out_json, &out_len));
    TEST_CHECK_NOT_NULL(ctx, out_json);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)out_len, (uint32_t)in_len);
    TEST_CHECK_TRUE(ctx, strcmp(out_json, TEST_SCENE_MIGRATION_V3_JSON) == 0);

    engine_result_ignore(allocator_free(ctx->allocator, out_json, out_len + 1U));
}

static void test_invalid_arguments(TestCaseContext *ctx)
{
    uint32_t ver = 0U;
    char *out_json = NULL;
    size_t out_len = 0U;
    TEST_CHECK_RESULT(ctx, scene_migration_detect_version(NULL, 0U, &ver), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_migration_detect_version("{}", 2U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_migration_upgrade(NULL, 0U, ctx->allocator, &out_json, &out_len),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_migration_upgrade("{}", 2U, NULL, &out_json, &out_len),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_cases[] = {
    {TEST_SCENE_MIGRATION_DETECT, test_detect_versions},
    {TEST_SCENE_MIGRATION_UPGRADE_V1, test_upgrade_v1_to_v3},
    {TEST_SCENE_MIGRATION_UPGRADE_V2, test_upgrade_v2_to_v3},
    {TEST_SCENE_MIGRATION_IDEMPOTENT, test_v3_remains_v3},
    {TEST_SCENE_MIGRATION_INVALID, test_invalid_arguments}
};

void test_scene_migration_registry_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SCENE_MIGRATION_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
