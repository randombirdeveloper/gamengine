#include "project/test_project_manager.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"
#include "project/project_manager.h"
#include "project/test_project_manager_defs.h"

static void test_manager_lifecycle(TestCaseContext *ctx)
{
    ProjectManager *mgr = NULL;
    EngineResult res = project_manager_create(ctx->allocator, &mgr);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, mgr);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)project_manager_get_status(mgr), (uint32_t)PROJECT_STATUS_UNLOADED);
    TEST_CHECK_TRUE(ctx, !project_manager_is_dirty(mgr));

    res = project_manager_destroy(mgr);
    TEST_CHECK_OK(ctx, res);
}

static void test_manager_new_save_open(TestCaseContext *ctx)
{
    ProjectManager *mgr = NULL;
    EngineResult res = project_manager_create(ctx->allocator, &mgr);
    TEST_CHECK_OK(ctx, res);

    res = project_manager_new_project(mgr, TEST_MGR_NAME, TEST_MGR_AUTHOR, PROJECT_DIMENSION_2D, TEST_MGR_ROOT);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)project_manager_get_status(mgr), (uint32_t)PROJECT_STATUS_LOADED);
    TEST_CHECK_TRUE(ctx, project_manager_is_dirty(mgr));

    const ProjectManifest *manifest = project_manager_get_manifest(mgr);
    TEST_CHECK_NOT_NULL(ctx, manifest);
    TEST_CHECK_CSTR_EQ(ctx, manifest->project_name, TEST_MGR_NAME);

    char buf[TEST_MGR_BUF_CAP];
    size_t written = TEST_MGR_ZERO_SZ;
    res = project_manager_save_project(mgr, buf, TEST_MGR_BUF_CAP, &written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !project_manager_is_dirty(mgr));

    res = project_manager_close_project(mgr);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)project_manager_get_status(mgr), (uint32_t)PROJECT_STATUS_UNLOADED);

    res = project_manager_open_project(mgr, buf, written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)project_manager_get_status(mgr), (uint32_t)PROJECT_STATUS_LOADED);
    TEST_CHECK_TRUE(ctx, !project_manager_is_dirty(mgr));

    const ProjectManifest *reopened = project_manager_get_manifest(mgr);
    TEST_CHECK_NOT_NULL(ctx, reopened);
    TEST_CHECK_CSTR_EQ(ctx, reopened->project_name, TEST_MGR_NAME);

    res = project_manager_destroy(mgr);
    TEST_CHECK_OK(ctx, res);
}

static void test_manager_invalid_arguments(TestCaseContext *ctx)
{
    ProjectManager *mgr = NULL;
    char buf[TEST_MGR_BUF_CAP];
    size_t written = TEST_MGR_ZERO_SZ;

    TEST_CHECK_RESULT(ctx, project_manager_create(NULL, &mgr), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manager_create(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manager_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, project_manager_new_project(NULL, TEST_MGR_NAME, TEST_MGR_AUTHOR, PROJECT_DIMENSION_2D, TEST_MGR_ROOT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manager_open_project(NULL, buf, TEST_MGR_BUF_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manager_save_project(NULL, buf, TEST_MGR_BUF_CAP, &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manager_close_project(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_NULL(ctx, project_manager_get_manifest(NULL));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)project_manager_get_status(NULL), (uint32_t)PROJECT_STATUS_UNLOADED);
    TEST_CHECK_TRUE(ctx, !project_manager_is_dirty(NULL));
}

static void test_manager_oom(TestCaseContext *ctx)
{
    FailingAllocator failer;
    Allocator *fail_alloc = NULL;
    EngineResult res = failing_allocator_init(&failer, ctx->allocator, TEST_MGR_OOM_COUNT, false, &fail_alloc);
    TEST_CHECK_OK(ctx, res);

    ProjectManager *mgr = NULL;
    res = project_manager_create(fail_alloc, &mgr);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_NULL(ctx, mgr);
}

static const TestCaseDesc MANAGER_TEST_CASES[] = {
    { TEST_CASE_PROJ_MGR_LIFECYCLE, test_manager_lifecycle },
    { TEST_CASE_PROJ_MGR_NEW_SAVE_OPEN, test_manager_new_save_open },
    { TEST_CASE_PROJ_MGR_INVALID, test_manager_invalid_arguments },
    { TEST_CASE_PROJ_MGR_OOM, test_manager_oom }
};

void test_project_manager_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_PROJECT_MANAGER_SUITE_NAME,
        .cases = MANAGER_TEST_CASES,
        .case_count = (size_t)(sizeof(MANAGER_TEST_CASES) / sizeof(MANAGER_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
