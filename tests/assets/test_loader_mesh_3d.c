#include "assets/test_loader_mesh_3d.h"
#include <string.h>
#include "assets/loader_mesh_3d.h"
#include "assets/test_loader_mesh_3d_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_mesh_3d_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    size_t v_bytes = (size_t)TEST_LOADER_MESH_3D_V_COUNT * sizeof(Vertex3D);
    size_t i_bytes = (size_t)TEST_LOADER_MESH_3D_I_COUNT * sizeof(uint32_t);
    size_t s_bytes = (size_t)TEST_LOADER_MESH_3D_SUBMESH_COUNT * sizeof(Submesh3D);
    size_t total_bytes = sizeof(Mesh3DHeaderDisk) + v_bytes + i_bytes + s_bytes;

    void *raw_buf = NULL;
    TEST_CHECK_OK(ctx, allocator_alloc(tracked, total_bytes, _Alignof(Mesh3DHeaderDisk), &raw_buf));
    memset(raw_buf, (int)MESH_3D_U32_ZERO, total_bytes);

    Mesh3DHeaderDisk *hdr = (Mesh3DHeaderDisk *)raw_buf;
    memcpy(hdr->magic, MESH_3D_MAGIC, MESH_3D_MAGIC_LEN);
    hdr->version = MESH_3D_FORMAT_VERSION;
    hdr->vertex_count = TEST_LOADER_MESH_3D_V_COUNT;
    hdr->index_count = TEST_LOADER_MESH_3D_I_COUNT;
    hdr->submesh_count = TEST_LOADER_MESH_3D_SUBMESH_COUNT;

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_mesh_3d_load(tracked, (const uint8_t *)raw_buf, total_bytes, &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetMesh3D *mesh = (AssetMesh3D *)asset_data;
    TEST_CHECK_U32_EQ(ctx, mesh->vertex_count, TEST_LOADER_MESH_3D_V_COUNT);
    TEST_CHECK_U32_EQ(ctx, mesh->index_count, TEST_LOADER_MESH_3D_I_COUNT);
    TEST_CHECK_U32_EQ(ctx, mesh->submesh_count, TEST_LOADER_MESH_3D_SUBMESH_COUNT);

    TEST_CHECK_OK(ctx, loader_mesh_3d_unload(tracked, asset_data));
    TEST_CHECK_OK(ctx, allocator_free(tracked, raw_buf, total_bytes));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_mesh_3d_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_mesh_3d_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_MESH_3D);
    TEST_CHECK_TRUE(ctx, loader_mesh_3d_can_hot_reload());

    uint8_t buffer[sizeof(Mesh3DHeaderDisk)];
    memset(buffer, (int)MESH_3D_U32_ZERO, sizeof(buffer));

    void *asset_data = NULL;
    TEST_CHECK_RESULT(ctx, loader_mesh_3d_load(NULL, buffer, sizeof(buffer), &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_mesh_3d_load(ctx->allocator, NULL, sizeof(buffer), &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_mesh_3d_load(ctx->allocator, buffer, sizeof(buffer), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_mesh_3d_load(ctx->allocator, buffer, (size_t)MESH_3D_U32_ZERO, &asset_data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    Mesh3DHeaderDisk *hdr = (Mesh3DHeaderDisk *)buffer;
    memcpy(hdr->magic, MESH_3D_MAGIC, MESH_3D_MAGIC_LEN);
    hdr->version = TEST_LOADER_MESH_3D_BAD_VERSION;
    TEST_CHECK_RESULT(ctx, loader_mesh_3d_load(ctx->allocator, buffer, sizeof(buffer), &asset_data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    TEST_CHECK_RESULT(ctx, loader_mesh_3d_unload(NULL, buffer), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_mesh_3d_unload(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_mesh_3d_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc LOADER_MESH_3D_CASES[] = {
    { TEST_LOADER_MESH_3D_CASE_NOMINAL, test_loader_mesh_3d_nominal_and_leak },
    { TEST_LOADER_MESH_3D_CASE_GUARDS, test_loader_mesh_3d_corrupt_and_guards }
};

void test_loader_mesh_3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_MESH_3D_SUITE_NAME;
    suite.cases = LOADER_MESH_3D_CASES;
    suite.case_count = sizeof(LOADER_MESH_3D_CASES) / sizeof(LOADER_MESH_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
