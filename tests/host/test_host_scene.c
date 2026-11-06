#include "host/test_host_scene.h"
#include "framework/test_assertions.h"
#include "host/engine_host.h"
#include "host/host_scene.h"
#include "host/test_host_scene_defs.h"

static void test_host_scene_lifecycle(TestCaseContext *ctx)
{
    HostConfig config = {0};
    config.is_headless = true;

    EngineHost *host = NULL;
    EngineResult res = host_create(&config, ctx->allocator, &host);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, host);

    res = host_scene_new(host, TEST_SCENE_NAME);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, host_scene_get_name(host), TEST_SCENE_NAME);
    TEST_CHECK_TRUE(ctx, host_scene_is_loaded(host));
    TEST_CHECK_U32_EQ(ctx, host_scene_entity_count(host), HOST_U32_ZERO);

    SceneValidationReport report = {0};
    EngineResult vres = host_scene_validate(host, "@scenes://nonexistent.scene", &report);
    TEST_CHECK_TRUE(ctx, vres != ENGINE_RESULT_OK || report.error_count > 0U);

    res = host_destroy(host);
    TEST_CHECK_OK(ctx, res);
}

static void test_host_scene_invalid_args(TestCaseContext *ctx)
{
    EngineResult res = host_scene_new(NULL, TEST_SCENE_NAME);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_scene_load(NULL, TEST_SCENE_URI);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    res = host_scene_save(NULL, TEST_SCENE_URI);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    SceneValidationReport dummy_report = {0};
    res = host_scene_validate(NULL, TEST_SCENE_URI, &dummy_report);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FALSE(ctx, host_scene_is_loaded(NULL));
    TEST_CHECK_U32_EQ(ctx, host_scene_entity_count(NULL), HOST_U32_ZERO);
}

static const TestCaseDesc HOST_SCENE_TEST_CASES[] = {
    { TEST_CASE_HOST_SCENE_LIFECYCLE, test_host_scene_lifecycle },
    { TEST_CASE_HOST_SCENE_INVALID_ARGS, test_host_scene_invalid_args }
};

void test_host_scene_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_HOST_SCENE_SUITE_NAME,
        .cases = HOST_SCENE_TEST_CASES,
        .case_count = (size_t)(sizeof(HOST_SCENE_TEST_CASES) / sizeof(HOST_SCENE_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
