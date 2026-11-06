#include "project/test_project_manifest_json_reader.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "project/project_manifest_json_reader.h"
#include "project/test_project_manifest_json_reader_defs.h"

static const char READER_TEST_V3_JSON[] =
    "{\n"
    "  \"SchemaVersion\": 3,\n"
    "  \"ProjectId\": \"hospital_fps\",\n"
    "  \"ProjectName\": \"HospitalFPS\",\n"
    "  \"GameVersion\": \"0.1.0\",\n"
    "  \"RequiredEngineVersion\": \"0.1.0\",\n"
    "  \"GameModule\": \"example_fps\",\n"
    "  \"GameModuleAbi\": 3,\n"
    "  \"DefaultLocale\": \"tr-TR\",\n"
    "  \"FallbackLocale\": \"en-US\",\n"
    "  \"TargetFps\": 60,\n"
    "  \"Window\": {\n"
    "    \"Width\": 1280,\n"
    "    \"Height\": 720,\n"
    "    \"Fullscreen\": false\n"
    "  },\n"
    "  \"StartScene\": \"@scenes://hospital_main.scene\",\n"
    "  \"VfsRoot\": \"data\",\n"
    "  \"SaveSchemaVersion\": 1\n"
    "}\n";

static const char READER_TEST_V1_JSON[] =
    "{\n"
    "  \"ProjectName\": \"HospitalFPS\",\n"
    "  \"Author\": \"Developer\",\n"
    "  \"EngineVersion\": \"0.1.0\",\n"
    "  \"GameModule\": \"example_fps\",\n"
    "  \"DefaultLocale\": \"tr-TR\",\n"
    "  \"TargetFps\": 60,\n"
    "  \"WindowWidth\": 1280,\n"
    "  \"WindowHeight\": 720,\n"
    "  \"StartScene\": \"@scenes://hospital_main.scene\",\n"
    "  \"VfsRoot\": \"data\"\n"
    "}\n";

static void test_manifest_reader_parse(TestCaseContext *ctx)
{
    ProjectManifest m = {0};
    EngineResult res = project_manifest_json_reader_parse(READER_TEST_V3_JSON, sizeof(READER_TEST_V3_JSON) - 1U, &m);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, m.schema_version, 3U);
    TEST_CHECK_CSTR_EQ(ctx, m.project_id, "hospital_fps");
    TEST_CHECK_CSTR_EQ(ctx, m.project_name, "HospitalFPS");
    TEST_CHECK_CSTR_EQ(ctx, m.game_version, "0.1.0");
    TEST_CHECK_CSTR_EQ(ctx, m.required_engine_version, "0.1.0");
    TEST_CHECK_CSTR_EQ(ctx, m.game_module, "example_fps");
    TEST_CHECK_U32_EQ(ctx, m.game_module_abi, 3U);
    TEST_CHECK_CSTR_EQ(ctx, m.default_locale, "tr-TR");
    TEST_CHECK_CSTR_EQ(ctx, m.fallback_locale, "en-US");
    TEST_CHECK_U32_EQ(ctx, m.target_fps, 60U);
    TEST_CHECK_U32_EQ(ctx, m.window.width, 1280U);
    TEST_CHECK_U32_EQ(ctx, m.window.height, 720U);
    TEST_CHECK_TRUE(ctx, !m.window.fullscreen);
    TEST_CHECK_CSTR_EQ(ctx, m.start_scene, "@scenes://hospital_main.scene");
    TEST_CHECK_CSTR_EQ(ctx, m.vfs_root, "data");
    TEST_CHECK_U32_EQ(ctx, m.save_schema_version, 1U);
}

static void test_manifest_reader_migrate(TestCaseContext *ctx)
{
    char out_buf[TEST_READER_BUF_CAP];
    size_t written = TEST_READER_ZERO_SZ;
    EngineResult res = project_manifest_json_reader_migrate(READER_TEST_V1_JSON, sizeof(READER_TEST_V1_JSON) - 1U, out_buf, sizeof(out_buf), &written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, written > TEST_READER_ZERO_SZ);
    TEST_CHECK_TRUE(ctx, strstr(out_buf, "\"SchemaVersion\": 3") != NULL);

    ProjectManifest m = {0};
    res = project_manifest_json_reader_parse(READER_TEST_V1_JSON, sizeof(READER_TEST_V1_JSON) - 1U, &m);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, m.schema_version, 3U);
    TEST_CHECK_CSTR_EQ(ctx, m.project_name, "HospitalFPS");
}

static void test_manifest_reader_invalid(TestCaseContext *ctx)
{
    ProjectManifest m = {0};
    char buf[TEST_READER_BUF_CAP];
    size_t written = TEST_READER_ZERO_SZ;

    TEST_CHECK_RESULT(ctx, project_manifest_json_reader_parse(NULL, 10U, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_reader_parse("{}", 2U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_reader_parse("{}", 0U, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, project_manifest_json_reader_migrate(NULL, 10U, buf, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_reader_migrate("{}", 0U, buf, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_reader_migrate("{}", 2U, NULL, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_reader_migrate("{}", 2U, buf, sizeof(buf), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc READER_TEST_CASES[] = {
    { TEST_CASE_PROJ_READER_PARSE, test_manifest_reader_parse },
    { TEST_CASE_PROJ_READER_MIGRATE, test_manifest_reader_migrate },
    { TEST_CASE_PROJ_READER_INVALID, test_manifest_reader_invalid }
};

void test_project_manifest_json_reader_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_PROJECT_MANIFEST_JSON_READER_SUITE_NAME,
        .cases = READER_TEST_CASES,
        .case_count = (size_t)(sizeof(READER_TEST_CASES) / sizeof(READER_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
