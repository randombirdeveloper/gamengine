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

static void test_large_and_invalid(TestCaseContext *ctx)
{
    const size_t prefix_bytes = sizeof(TEST_MESH_OBJ_PREFIX) - MESH_OBJ_SIZE_ONE;
    const size_t face_bytes = sizeof(TEST_MESH_OBJ_NEGATIVE_FACE) - MESH_OBJ_SIZE_ONE;
    const size_t bytes = prefix_bytes + TEST_MESH_OBJ_LARGE_FACES * face_bytes;
    uint8_t *text = NULL;
    TEST_CHECK_OK(ctx, allocator_alloc(ctx->allocator, bytes, _Alignof(uint8_t), (void **)&text));
    memcpy(text, TEST_MESH_OBJ_PREFIX, prefix_bytes);
    for (size_t index = MESH_OBJ_SIZE_ZERO; index < TEST_MESH_OBJ_LARGE_FACES; index += MESH_OBJ_SIZE_ONE) {
        memcpy(text + prefix_bytes + index * face_bytes, TEST_MESH_OBJ_NEGATIVE_FACE, face_bytes);
    }
    AssetMesh3D *mesh = NULL;
    TEST_CHECK_OK(ctx, mesh_obj_load_from_bytes(ctx->allocator, text, bytes, &mesh));
    TEST_CHECK_U32_EQ(ctx, mesh->index_count, TEST_MESH_OBJ_LARGE_FACES * TEST_MESH_OBJ_TRIANGLE_INDICES);
    TEST_CHECK_U32_EQ(ctx, mesh->indices[mesh->index_count - MESH_OBJ_U32_ONE], MESH_OBJ_U32_TWO);
    TEST_CHECK_OK(ctx, mesh_obj_free(ctx->allocator, mesh));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, text, bytes));
    static const char *const invalid[] = {TEST_MESH_OBJ_BAD_INDEX, TEST_MESH_OBJ_BAD_FLOAT, TEST_MESH_OBJ_BAD_LINE};
    for (size_t index = MESH_OBJ_SIZE_ZERO; index < sizeof(invalid) / sizeof(invalid[MESH_OBJ_SIZE_ZERO]); index += MESH_OBJ_SIZE_ONE) {
        TEST_CHECK_RESULT(ctx, mesh_obj_load_from_bytes(ctx->allocator, (const uint8_t *)invalid[index], strlen(invalid[index]), &mesh),
            ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
        TEST_CHECK_TRUE(ctx, mesh == NULL);
    }
    TEST_CHECK_OK(ctx, mesh_obj_load_from_bytes(ctx->allocator, (const uint8_t *)TEST_MESH_OBJ_POLYGON,
        sizeof(TEST_MESH_OBJ_POLYGON) - MESH_OBJ_SIZE_ONE, &mesh));
    TEST_CHECK_U32_EQ(ctx, mesh->index_count, TEST_MESH_OBJ_POLYGON_INDICES);
    TEST_CHECK_OK(ctx, mesh_obj_free(ctx->allocator, mesh));
}

static const TestCaseDesc MESH_OBJ_LOADER_CASES[] = {
    { TEST_MESH_OBJ_CASE_LARGE, test_large_and_invalid },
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
