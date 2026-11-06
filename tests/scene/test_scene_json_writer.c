#include "scene/test_scene_json_writer.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "scene/scene_json_writer.h"
#include "scene/scene_json_writer_defs.h"
#include "scene/scene_opaque_component_store.h"
#include "scene/test_scene_json_writer_defs.h"
#include "vfs/vfs_backend_mock.h"

static void test_write_empty_scene(TestCaseContext *ctx)
{
    SceneSaveOptions opts = {
        .scene_id = TEST_SCENE_WRITER_ID,
        .schema_version = SCENE_WRITER_DEFAULT_SCHEMA_VERSION,
        .create_backup = false
    };
    char *out_json = NULL;
    size_t out_len = 0U;
    TEST_CHECK_OK(ctx, scene_json_writer_write_buffer(NULL, NULL, NULL, &opts, ctx->allocator, &out_json, &out_len));
    TEST_CHECK_NOT_NULL(ctx, out_json);
    TEST_CHECK_TRUE(ctx, out_len > 0U);
    TEST_CHECK_TRUE(ctx, strstr(out_json, "\"SchemaVersion\": 3") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(out_json, TEST_SCENE_WRITER_ID) != NULL);
    TEST_CHECK_TRUE(ctx, strstr(out_json, "\"Entities\": [") != NULL);

    engine_result_ignore(allocator_free(ctx->allocator, out_json, out_len + 1U));
}

static void test_write_opaque_components_roundtrip(TestCaseContext *ctx)
{
    SceneOpaqueComponentStore opaque = {0};
    TEST_CHECK_OK(ctx, scene_opaque_store_init(&opaque));

    const char *payload = "\"raw\":999";
    TEST_CHECK_OK(ctx, scene_opaque_store_add(&opaque, 1U, "UnknownGadget", payload, strlen(payload)));

    SceneSaveOptions opts = {
        .scene_id = "roundtrip_test",
        .schema_version = 3U,
        .create_backup = false
    };
    char *out_json = NULL;
    size_t out_len = 0U;
    TEST_CHECK_OK(ctx, scene_json_writer_write_buffer(NULL, NULL, &opaque, &opts, ctx->allocator, &out_json, &out_len));
    TEST_CHECK_NOT_NULL(ctx, out_json);
    TEST_CHECK_TRUE(ctx, strstr(out_json, "UnknownGadget") != NULL);
    TEST_CHECK_TRUE(ctx, strstr(out_json, "\"raw\":999") != NULL);

    engine_result_ignore(allocator_free(ctx->allocator, out_json, out_len + 1U));
}

static void test_save_vfs_with_backup(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));

    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("scenes"), 0U, vfs_backend_mock_as_backend(mock), true));

    SceneSaveOptions opts = {
        .scene_id = "test_vfs",
        .schema_version = 3U,
        .create_backup = true
    };

    TEST_CHECK_OK(ctx, scene_json_writer_save_vfs(NULL, NULL, NULL, &opts, &vfs,
        TEST_SCENE_WRITER_TEST_URI, ctx->allocator));

    uint8_t *read_buf = NULL;
    size_t read_sz = 0U;
    TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&vfs, string_view_from_cstr(TEST_SCENE_WRITER_TEST_URI),
        ctx->allocator, &read_buf, &read_sz));
    TEST_CHECK_NOT_NULL(ctx, read_buf);
    TEST_CHECK_TRUE(ctx, read_sz > 0U);
    engine_result_ignore(allocator_free(ctx->allocator, read_buf, read_sz));

    TEST_CHECK_OK(ctx, scene_json_writer_save_vfs(NULL, NULL, NULL, &opts, &vfs,
        TEST_SCENE_WRITER_TEST_URI, ctx->allocator));

    uint8_t *bak_buf = NULL;
    size_t bak_sz = 0U;
    TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&vfs, string_view_from_cstr(TEST_SCENE_WRITER_TEST_BAK),
        ctx->allocator, &bak_buf, &bak_sz));
    TEST_CHECK_NOT_NULL(ctx, bak_buf);
    TEST_CHECK_TRUE(ctx, bak_sz > 0U);
    engine_result_ignore(allocator_free(ctx->allocator, bak_buf, bak_sz));

    engine_result_ignore(vfs_context_destroy(&vfs));
}

static void test_invalid_arguments(TestCaseContext *ctx)
{
    char *out_json = NULL;
    size_t out_len = 0U;
    TEST_CHECK_RESULT(ctx, scene_json_writer_write_buffer(NULL, NULL, NULL, NULL, NULL, &out_json, &out_len),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, scene_json_writer_save_vfs(NULL, NULL, NULL, NULL, NULL, NULL, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_cases[] = {
    {TEST_SCENE_WRITER_EMPTY, test_write_empty_scene},
    {TEST_SCENE_WRITER_ROUNDTRIP, test_write_opaque_components_roundtrip},
    {TEST_SCENE_WRITER_VFS, test_save_vfs_with_backup},
    {TEST_SCENE_WRITER_INVALID, test_invalid_arguments}
};

void test_scene_json_writer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SCENE_WRITER_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
