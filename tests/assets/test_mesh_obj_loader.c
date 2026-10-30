#include "assets/test_mesh_obj_loader.h"
#include <string.h>
#include "assets/mesh_obj_loader.h"
#include "assets/test_mesh_obj_loader_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_mesh_obj_loader_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    const char *obj_text = TEST_MESH_OBJ_CUBE_TEXT;
    size_t text_len = strlen(obj_text);

    AssetMesh3D *mesh = NULL;
    TEST_CHECK_OK(ctx, mesh_obj_load_from_bytes(tracked, (const uint8_t *)obj_text, text_len, &mesh));
    TEST_CHECK_TRUE(ctx, mesh != NULL);
    TEST_CHECK_U32_EQ(ctx, mesh->vertex_count, TEST_MESH_OBJ_EXPECTED_V);
    TEST_CHECK_U32_EQ(ctx, mesh->index_count, TEST_MESH_OBJ_EXPECTED_I);
    TEST_CHECK_U32_EQ(ctx, mesh->submesh_count, 1U);

    TEST_CHECK_OK(ctx, mesh_obj_free(tracked, mesh));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_mesh_obj_loader_guards_and_corrupt(TestCaseContext *ctx)
{
    AssetMesh3D *mesh = NULL;
    const char *obj_text = TEST_MESH_OBJ_CUBE_TEXT;
    size_t text_len = strlen(obj_text);

    TEST_CHECK_RESULT(ctx, mesh_obj_load_from_bytes(NULL, (const uint8_t *)obj_text, text_len, &mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_obj_load_from_bytes(ctx->allocator, NULL, text_len, &mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_obj_load_from_bytes(ctx->allocator, (const uint8_t *)obj_text, text_len, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_obj_load_from_bytes(ctx->allocator, (const uint8_t *)obj_text, 0, &mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    const char *empty_obj = "# Just a comment\n";
    TEST_CHECK_RESULT(ctx, mesh_obj_load_from_bytes(ctx->allocator, (const uint8_t *)empty_obj, strlen(empty_obj), &mesh), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    TEST_CHECK_RESULT(ctx, mesh_obj_free(NULL, (AssetMesh3D *)1), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_obj_free(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_mesh_obj_loader_oom_sweep(TestCaseContext *ctx)
{
    const char *obj_text = TEST_MESH_OBJ_CUBE_TEXT;
    size_t text_len = strlen(obj_text);

    for (size_t fail_idx = 1; fail_idx <= 6; ++fail_idx) {
        FailingAllocator failing = {0};
        Allocator *failing_alloc = NULL;
        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;

        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
        TEST_CHECK_OK(ctx, failing_allocator_init(&failing, tracked, fail_idx, false, &failing_alloc));

        AssetMesh3D *mesh = NULL;
        EngineResult res = mesh_obj_load_from_bytes(failing_alloc, (const uint8_t *)obj_text, text_len, &mesh);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, mesh_obj_free(failing_alloc, mesh));
        }

        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }
}

static const TestCaseDesc MESH_OBJ_LOADER_CASES[] = {
    { TEST_MESH_OBJ_LOADER_CASE_NOMINAL, test_mesh_obj_loader_nominal_and_leak },
    { TEST_MESH_OBJ_LOADER_CASE_GUARDS, test_mesh_obj_loader_guards_and_corrupt },
    { TEST_MESH_OBJ_LOADER_CASE_OOM, test_mesh_obj_loader_oom_sweep }
};

void test_mesh_obj_loader_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MESH_OBJ_LOADER_SUITE_NAME;
    suite.cases = MESH_OBJ_LOADER_CASES;
    suite.case_count = sizeof(MESH_OBJ_LOADER_CASES) / sizeof(MESH_OBJ_LOADER_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
