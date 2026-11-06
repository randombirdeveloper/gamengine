#include "project/test_project_manifest_json_writer.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "project/project_manifest_json_writer.h"
#include "project/test_project_manifest_json_writer_defs.h"

static void test_manifest_writer_write(TestCaseContext *ctx)
{
    ProjectManifest m = project_manifest_default();
    char buf[TEST_WRITER_BUF_CAP];
    size_t written = TEST_WRITER_ZERO_SZ;
    EngineResult res = project_manifest_json_writer_write(&m, buf, sizeof(buf), &written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, written > TEST_WRITER_ZERO_SZ);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"SchemaVersion\": 3") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"ProjectId\": \"hospital_fps\"") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"GameModuleAbi\": 3") != NULL);
}

static void test_manifest_writer_invalid(TestCaseContext *ctx)
{
    ProjectManifest m = project_manifest_default();
    char buf[TEST_WRITER_BUF_CAP];
    size_t written = TEST_WRITER_ZERO_SZ;

    TEST_CHECK_RESULT(ctx, project_manifest_json_writer_write(NULL, buf, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_writer_write(&m, NULL, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_writer_write(&m, buf, sizeof(buf), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_writer_write(&m, buf, 0U, &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_writer_write(&m, buf, 10U, &written), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static const TestCaseDesc WRITER_TEST_CASES[] = {
    { TEST_CASE_PROJ_WRITER_WRITE, test_manifest_writer_write },
    { TEST_CASE_PROJ_WRITER_INVALID, test_manifest_writer_invalid }
};

void test_project_manifest_json_writer_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_PROJECT_MANIFEST_JSON_WRITER_SUITE_NAME,
        .cases = WRITER_TEST_CASES,
        .case_count = (size_t)(sizeof(WRITER_TEST_CASES) / sizeof(WRITER_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
