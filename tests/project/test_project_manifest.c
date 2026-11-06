#include "project/test_project_manifest.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "project/project_manifest.h"
#include "project/test_project_manifest_defs.h"

static void test_manifest_default_and_init(TestCaseContext *ctx)
{
    ProjectManifest m = project_manifest_default();
    TEST_CHECK_U32_EQ(ctx, m.schema_version, PROJECT_SCHEMA_VERSION_3);
    TEST_CHECK_CSTR_EQ(ctx, m.project_id, PROJECT_DEFAULT_ID);
    TEST_CHECK_CSTR_EQ(ctx, m.project_name, PROJECT_DEFAULT_NAME);
    TEST_CHECK_CSTR_EQ(ctx, m.game_version, PROJECT_DEFAULT_GAME_VERSION);
    TEST_CHECK_CSTR_EQ(ctx, m.required_engine_version, PROJECT_DEFAULT_ENGINE_VERSION);
    TEST_CHECK_CSTR_EQ(ctx, m.game_module, PROJECT_DEFAULT_MODULE);
    TEST_CHECK_U32_EQ(ctx, m.game_module_abi, PROJECT_DEFAULT_MODULE_ABI);
    TEST_CHECK_CSTR_EQ(ctx, m.default_locale, PROJECT_DEFAULT_LOCALE);
    TEST_CHECK_CSTR_EQ(ctx, m.fallback_locale, PROJECT_DEFAULT_FALLBACK_LOCALE);
    TEST_CHECK_U32_EQ(ctx, m.target_fps, PROJECT_DEFAULT_FPS);
    TEST_CHECK_U32_EQ(ctx, m.window.width, PROJECT_DEFAULT_WIDTH);
    TEST_CHECK_U32_EQ(ctx, m.window.height, PROJECT_DEFAULT_HEIGHT);
    TEST_CHECK_CSTR_EQ(ctx, m.start_scene, PROJECT_DEFAULT_SCENE);
    TEST_CHECK_CSTR_EQ(ctx, m.vfs_root, PROJECT_DEFAULT_VFS_ROOT);
    TEST_CHECK_U32_EQ(ctx, m.save_schema_version, PROJECT_DEFAULT_SAVE_SCHEMA);

    ProjectManifest custom = {0};
    EngineResult res = project_manifest_init(&custom, TEST_PROJ_NAME, TEST_PROJ_AUTHOR, PROJECT_DIMENSION_3D);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, custom.project_name, TEST_PROJ_NAME);
    TEST_CHECK_CSTR_EQ(ctx, custom.author, TEST_PROJ_AUTHOR);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)custom.dimension_mode, (uint32_t)PROJECT_DIMENSION_3D);
}

static void test_manifest_serialize_roundtrip(TestCaseContext *ctx)
{
    ProjectManifest orig = project_manifest_default();
    char buf[TEST_PROJ_BUF_CAP];
    size_t written = TEST_PROJ_ZERO_SZ;
    EngineResult res = project_manifest_serialize(&orig, buf, TEST_PROJ_BUF_CAP, &written);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, written > TEST_PROJ_ZERO_SZ);

    ProjectManifest loaded = {0};
    res = project_manifest_deserialize(buf, written, &loaded);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, loaded.schema_version, PROJECT_SCHEMA_VERSION_3);
    TEST_CHECK_CSTR_EQ(ctx, loaded.project_id, orig.project_id);
    TEST_CHECK_CSTR_EQ(ctx, loaded.project_name, orig.project_name);
    TEST_CHECK_CSTR_EQ(ctx, loaded.game_version, orig.game_version);
    TEST_CHECK_CSTR_EQ(ctx, loaded.required_engine_version, orig.required_engine_version);
    TEST_CHECK_CSTR_EQ(ctx, loaded.game_module, orig.game_module);
    TEST_CHECK_U32_EQ(ctx, loaded.game_module_abi, orig.game_module_abi);
    TEST_CHECK_CSTR_EQ(ctx, loaded.default_locale, orig.default_locale);
    TEST_CHECK_CSTR_EQ(ctx, loaded.fallback_locale, orig.fallback_locale);
    TEST_CHECK_U32_EQ(ctx, loaded.target_fps, orig.target_fps);
    TEST_CHECK_U32_EQ(ctx, loaded.window.width, orig.window.width);
    TEST_CHECK_U32_EQ(ctx, loaded.window.height, orig.window.height);
    TEST_CHECK_CSTR_EQ(ctx, loaded.start_scene, orig.start_scene);
    TEST_CHECK_CSTR_EQ(ctx, loaded.vfs_root, orig.vfs_root);
    TEST_CHECK_U32_EQ(ctx, loaded.save_schema_version, orig.save_schema_version);
}

static void test_manifest_validation(TestCaseContext *ctx)
{
    ProjectManifest m = project_manifest_default();
    TEST_CHECK_OK(ctx, project_manifest_validate(&m));
    TEST_CHECK_OK(ctx, project_manifest_validate_engine_version(&m, PROJECT_DEFAULT_ENGINE_VERSION));
    TEST_CHECK_OK(ctx, project_manifest_validate_module_abi(&m, PROJECT_DEFAULT_MODULE_ABI));
    TEST_CHECK_OK(ctx, project_manifest_validate_save_version(&m, PROJECT_DEFAULT_SAVE_SCHEMA));

    ProjectManifest invalid_schema = m;
    invalid_schema.schema_version = 99U;
    TEST_CHECK_RESULT(ctx, project_manifest_validate(&invalid_schema), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);

    ProjectManifest invalid_abi = m;
    invalid_abi.game_module_abi = 99U;
    TEST_CHECK_RESULT(ctx, project_manifest_validate(&invalid_abi), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_validate_module_abi(&m, 99U), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);

    ProjectManifest invalid_engine = m;
    invalid_engine.required_engine_version[0] = '\0';
    TEST_CHECK_RESULT(ctx, project_manifest_validate(&invalid_engine), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_validate_engine_version(&m, "9.9.9"), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);

    ProjectManifest invalid_save = m;
    invalid_save.save_schema_version = 0U;
    TEST_CHECK_RESULT(ctx, project_manifest_validate(&invalid_save), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_validate_save_version(&m, 0U), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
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
    TEST_CHECK_RESULT(ctx, project_manifest_deserialize(buf, TEST_PROJ_ZERO_SZ, &m), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, project_manifest_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_validate_engine_version(NULL, PROJECT_DEFAULT_ENGINE_VERSION), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_validate_module_abi(NULL, PROJECT_DEFAULT_MODULE_ABI), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, project_manifest_validate_save_version(NULL, PROJECT_DEFAULT_SAVE_SCHEMA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc MANIFEST_TEST_CASES[] = {
    { TEST_CASE_PROJ_MAN_DEFAULT, test_manifest_default_and_init },
    { TEST_CASE_PROJ_MAN_SERIALIZE, test_manifest_serialize_roundtrip },
    { TEST_CASE_PROJ_MAN_VALIDATE, test_manifest_validation },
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
