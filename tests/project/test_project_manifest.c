#include "project/test_project_manifest.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "project/project_manifest.h"
#include "project/test_project_manifest_defs.h"

static void test_manifest_default_and_init(TestCaseContext *ctx)
{
    ProjectManifest m = project_manifest_default();
    TEST_CHECK_CSTR_EQ(ctx, m.project_name, PROJECT_DEFAULT_NAME);
    TEST_CHECK_CSTR_EQ(ctx, m.author, PROJECT_DEFAULT_AUTHOR);
    TEST_CHECK_U32_EQ(ctx, m.target_fps, PROJECT_DEFAULT_FPS);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)m.dimension_mode, (uint32_t)PROJECT_DIMENSION_2D);

    ProjectManifest custom = {0};
    EngineResult res = project_manifest_init(&custom, TEST_PROJ_NAME, TEST_PROJ_AUTHOR, PROJECT_DIMENSION_3D);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, custom.project_name, TEST_PROJ_NAME);
    TEST_CHECK_CSTR_EQ(ctx, custom.author, TEST_PROJ_AUTHOR);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)custom.dimension_mode, (uint32_t)PROJECT_DIMENSION_3D);
}

static void test_manifest_serialize_roundtrip(TestCaseContext *ctx)
{
    ProjectManifest orig = {0};
    EngineResult res = project_manifest_init(&orig, TEST_PROJ_NAME, TEST_PROJ_AUTHOR, PROJECT_DIMENSION_2D);
    TEST_CHECK_OK(ctx, res);

    char buf[TEST_PROJ_BUF_CAP];
    size_t written = TEST_PROJ_ZERO_SZ;
    res = project_manifest_serialize(&orig, buf, TEST_PROJ_BUF_CAP, &written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)written, (uint32_t)PROJECT_MANIFEST_BINARY_SIZE);

    ProjectManifest loaded = {0};
    res = project_manifest_deserialize(buf, written, &loaded);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, loaded.project_name, TEST_PROJ_NAME);
    TEST_CHECK_CSTR_EQ(ctx, loaded.author, TEST_PROJ_AUTHOR);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)loaded.dimension_mode, (uint32_t)PROJECT_DIMENSION_2D);
    TEST_CHECK_U32_EQ(ctx, loaded.target_fps, PROJECT_DEFAULT_FPS);
}

static void test_manifest_invalid_arguments(TestCaseContext *ctx)
{
    ProjectManifest m = {0};
    char buf[TEST_PROJ_BUF_CAP];
    size_t written = TEST_PROJ_ZERO_SZ;

    TEST_CHECK_RESULT(ctx, project_manifest_init(NULL, TEST_PROJ_NAME, TEST_PROJ_AUTHOR, PROJECT_DIMENSION_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_init(&m, NULL, TEST_PROJ_AUTHOR, PROJECT_DIMENSION_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_init(&m, TEST_PROJ_NAME, NULL, PROJECT_DIMENSION_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, project_manifest_serialize(NULL, buf, TEST_PROJ_BUF_CAP, &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_serialize(&m, NULL, TEST_PROJ_BUF_CAP, &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_serialize(&m, buf, TEST_PROJ_BUF_CAP, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_serialize(&m, buf, TEST_PROJ_SMALL_CAP, &written), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    TEST_CHECK_RESULT(ctx, project_manifest_deserialize(NULL, TEST_PROJ_BUF_CAP, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_deserialize(buf, TEST_PROJ_BUF_CAP, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_deserialize(buf, TEST_PROJ_SMALL_CAP, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memset(buf, (int)PROJECT_ZERO_U32, TEST_PROJ_BUF_CAP);
    TEST_CHECK_RESULT(ctx, project_manifest_deserialize(buf, TEST_PROJ_BUF_CAP, &m), ENGINE_RESULT_ERR_NOT_FOUND);
}

static const TestCaseDesc MANIFEST_TEST_CASES[] = {
    { TEST_CASE_PROJ_MAN_DEFAULT, test_manifest_default_and_init },
    { TEST_CASE_PROJ_MAN_SERIALIZE, test_manifest_serialize_roundtrip },
    { TEST_CASE_PROJ_MAN_INVALID, test_manifest_invalid_arguments }
};

void test_project_manifest_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_PROJECT_MANIFEST_SUITE_NAME,
        .cases = MANIFEST_TEST_CASES,
        .case_count = (size_t)(sizeof(MANIFEST_TEST_CASES) / sizeof(MANIFEST_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
