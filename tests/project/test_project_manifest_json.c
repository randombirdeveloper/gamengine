#include "project/test_project_manifest_json.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "project/project_manifest_json.h"
#include "project/test_project_manifest_json_defs.h"

static const char CANONICAL_V3_JSON[] =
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

static const char LEGACY_V1_JSON[] =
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

static void test_manifest_json_write(TestCaseContext *ctx)
{
    ProjectManifest m = project_manifest_default();
    char buf[TEST_JSON_BUF_CAP];
    size_t written = TEST_JSON_ZERO_SZ;
    EngineResult res = project_manifest_json_write(&m, buf, sizeof(buf), &written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, written > TEST_JSON_ZERO_SZ);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"SchemaVersion\": 3") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"ProjectId\": \"hospital_fps\"") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"GameModuleAbi\": 3") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"FallbackLocale\": \"en-US\"") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(buf, "\"SaveSchemaVersion\": 1") != NULL);
}

static void test_manifest_json_parse(TestCaseContext *ctx)
{
    ProjectManifest m = {0};
    EngineResult res = project_manifest_json_parse(CANONICAL_V3_JSON, sizeof(CANONICAL_V3_JSON) - 1U, &m);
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

static void test_manifest_json_migrate(TestCaseContext *ctx)
{
    char out_buf[TEST_JSON_BUF_CAP];
    size_t written = TEST_JSON_ZERO_SZ;
    EngineResult res = project_manifest_json_migrate(LEGACY_V1_JSON, sizeof(LEGACY_V1_JSON) - 1U, out_buf, sizeof(out_buf), &written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, written > TEST_JSON_ZERO_SZ);
    TEST_CHECK_TRUE(ctx, strstr(out_buf, "\"SchemaVersion\": 3") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(out_buf, "\"GameModuleAbi\": 3") != NULL);

    ProjectManifest m = {0};
    res = project_manifest_json_parse(LEGACY_V1_JSON, sizeof(LEGACY_V1_JSON) - 1U, &m);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, m.schema_version, 3U);
    TEST_CHECK_CSTR_EQ(ctx, m.project_name, "HospitalFPS");
    TEST_CHECK_U32_EQ(ctx, m.game_module_abi, 3U);
    TEST_CHECK_U32_EQ(ctx, m.window.width, 1280U);
    TEST_CHECK_U32_EQ(ctx, m.window.height, 720U);
}

static void test_manifest_json_invalid(TestCaseContext *ctx)
{
    ProjectManifest m = {0};
    char buf[TEST_JSON_BUF_CAP];
    size_t written = TEST_JSON_ZERO_SZ;

    TEST_CHECK_RESULT(ctx, project_manifest_json_parse(NULL, 10U, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_parse("{}", 2U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_parse("{}", 0U, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, project_manifest_json_write(NULL, buf, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_write(&m, NULL, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_write(&m, buf, sizeof(buf), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_write(&m, buf, 0U, &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_write(&m, buf, 10U, &written), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    TEST_CHECK_RESULT(ctx, project_manifest_json_migrate(NULL, 10U, buf, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_migrate("{}", 0U, buf, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_migrate("{}", 2U, NULL, sizeof(buf), &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_json_migrate("{}", 2U, buf, sizeof(buf), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    const char incomplete_json[] = "{\n  \"SchemaVersion\": 3,\n  \"ProjectId\": \"test\"\n}";
    TEST_CHECK_RESULT(ctx, project_manifest_json_parse(incomplete_json, sizeof(incomplete_json) - 1U, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc JSON_TEST_CASES[] = {
    { TEST_CASE_PROJ_JSON_PARSE, test_manifest_json_parse },
    { TEST_CASE_PROJ_JSON_WRITE, test_manifest_json_write },
    { TEST_CASE_PROJ_JSON_MIGRATE, test_manifest_json_migrate },
    { TEST_CASE_PROJ_JSON_INVALID, test_manifest_json_invalid }
};

void test_project_manifest_json_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_PROJECT_MANIFEST_JSON_SUITE_NAME,
        .cases = JSON_TEST_CASES,
        .case_count = (size_t)(sizeof(JSON_TEST_CASES) / sizeof(JSON_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
