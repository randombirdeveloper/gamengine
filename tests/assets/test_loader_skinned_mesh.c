#include "assets/test_loader_skinned_mesh.h"
#include <string.h>
#include <math.h>
#include "assets/loader_skinned_mesh.h"
#include "assets/loader_skinned_mesh_defs.h"
#include "assets/test_loader_skinned_mesh_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "memory/failing_allocator.h"

static size_t build_valid_skinned_mesh_bytes(uint8_t *buf, size_t max_bytes)
{
    size_t total = LOADER_SKINNED_MESH_HEADER_SIZE +
        (size_t)TEST_LOADER_SKINNED_MESH_VERTICES * LOADER_SKINNED_MESH_VERTEX_DISK_SIZE +
        (size_t)TEST_LOADER_SKINNED_MESH_INDICES * sizeof(uint32_t) +
        (size_t)TEST_LOADER_SKINNED_MESH_SUBMESHES * LOADER_SKINNED_MESH_SUBMESH_DISK_SIZE;
    if (max_bytes < total) { return SIZE_ZERO; }
    memset(buf, (int)U32_ZERO, total);
    memcpy(buf + LOADER_SKINNED_MESH_HEADER_OFF_MAGIC, SKINNED_MESH_MAGIC, SKINNED_MESH_MAGIC_LEN);
    uint32_t version = SKINNED_MESH_FORMAT_VERSION;
    uint32_t verts = TEST_LOADER_SKINNED_MESH_VERTICES;
    uint32_t indices = TEST_LOADER_SKINNED_MESH_INDICES;
    uint32_t subs = TEST_LOADER_SKINNED_MESH_SUBMESHES;
    memcpy(buf + LOADER_SKINNED_MESH_HEADER_OFF_VERSION, &version, sizeof(version));
    memcpy(buf + LOADER_SKINNED_MESH_HEADER_OFF_VERTICES, &verts, sizeof(verts));
    memcpy(buf + LOADER_SKINNED_MESH_HEADER_OFF_INDICES, &indices, sizeof(indices));
    memcpy(buf + LOADER_SKINNED_MESH_HEADER_OFF_SUBMESHES, &subs, sizeof(subs));

    AABB3 bounds = {
        .min = { -TEST_LOADER_SKINNED_MESH_F32_ONE, -TEST_LOADER_SKINNED_MESH_F32_ONE, -TEST_LOADER_SKINNED_MESH_F32_ONE },
        .max = { TEST_LOADER_SKINNED_MESH_F32_ONE, TEST_LOADER_SKINNED_MESH_F32_ONE, TEST_LOADER_SKINNED_MESH_F32_ONE }
    };
    memcpy(buf + LOADER_SKINNED_MESH_HEADER_OFF_BOUNDS, &bounds, sizeof(AABB3));

    uint8_t *cursor = buf + LOADER_SKINNED_MESH_HEADER_SIZE;
    for (uint32_t i = U32_ZERO; i < verts; i += U32_ONE) {
        Vec3 pos = { (float)i, TEST_LOADER_SKINNED_MESH_F32_ZERO, TEST_LOADER_SKINNED_MESH_F32_ZERO };
        Vec3 nrm = { TEST_LOADER_SKINNED_MESH_F32_ZERO, TEST_LOADER_SKINNED_MESH_F32_ONE, TEST_LOADER_SKINNED_MESH_F32_ZERO };
        Vec2 uv = { TEST_LOADER_SKINNED_MESH_F32_ZERO, TEST_LOADER_SKINNED_MESH_F32_ZERO };
        uint8_t j_idx[SKINNED_MESH_MAX_INFLUENCES] = { (uint8_t)i, (uint8_t)U32_ZERO, (uint8_t)U32_ZERO, (uint8_t)U32_ZERO };
        float j_w[SKINNED_MESH_MAX_INFLUENCES] = { TEST_LOADER_SKINNED_MESH_F32_ONE, TEST_LOADER_SKINNED_MESH_F32_ZERO, TEST_LOADER_SKINNED_MESH_F32_ZERO, TEST_LOADER_SKINNED_MESH_F32_ZERO };

        memcpy(cursor, &pos, sizeof(Vec3));
        cursor += sizeof(Vec3);
        memcpy(cursor, &nrm, sizeof(Vec3));
        cursor += sizeof(Vec3);
        memcpy(cursor, &uv, sizeof(Vec2));
        cursor += sizeof(Vec2);
        memcpy(cursor, j_idx, SKINNED_MESH_MAX_INFLUENCES);
        cursor += SKINNED_MESH_MAX_INFLUENCES;
        memcpy(cursor, j_w, sizeof(float) * SKINNED_MESH_MAX_INFLUENCES);
        cursor += sizeof(float) * SKINNED_MESH_MAX_INFLUENCES;
    }

    for (uint32_t i = U32_ZERO; i < indices; i += U32_ONE) {
        memcpy(cursor, &i, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
    }

    uint32_t first_idx = U32_ZERO;
    uint32_t idx_count = indices;
    uint32_t mat_slot = U32_ZERO;
    memcpy(cursor, &first_idx, sizeof(uint32_t));
    cursor += sizeof(uint32_t);
    memcpy(cursor, &idx_count, sizeof(uint32_t));
    cursor += sizeof(uint32_t);
    memcpy(cursor, &mat_slot, sizeof(uint32_t));
    cursor += sizeof(uint32_t);
    memcpy(cursor, &bounds, sizeof(AABB3));
    return total;
}

static void test_loader_skinned_mesh_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    uint8_t buf[1024] = {0};
    size_t total = build_valid_skinned_mesh_bytes(buf, sizeof(buf));
    TEST_CHECK_TRUE(ctx, total > SIZE_ZERO);

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_skinned_mesh_load(tracked, buf, total, &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetSkinnedMesh *mesh = (AssetSkinnedMesh *)asset_data;
    TEST_CHECK_U32_EQ(ctx, mesh->vertex_count, TEST_LOADER_SKINNED_MESH_VERTICES);
    TEST_CHECK_U32_EQ(ctx, mesh->index_count, TEST_LOADER_SKINNED_MESH_INDICES);
    TEST_CHECK_U32_EQ(ctx, mesh->submesh_count, TEST_LOADER_SKINNED_MESH_SUBMESHES);
    TEST_CHECK_FLOAT_NEAR(ctx, mesh->vertices[INDEX_FIRST].position.x, TEST_LOADER_SKINNED_MESH_F32_ZERO, 0.001f);
    TEST_CHECK_FLOAT_NEAR(ctx, mesh->vertices[INDEX_FIRST].joint_weights[INDEX_FIRST], TEST_LOADER_SKINNED_MESH_F32_ONE, 0.001f);

    TEST_CHECK_OK(ctx, loader_skinned_mesh_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_skinned_mesh_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_skinned_mesh_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_SKINNED_MESH);
    TEST_CHECK_TRUE(ctx, !loader_skinned_mesh_can_hot_reload());
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t buf[1024] = {0};
    size_t total = build_valid_skinned_mesh_bytes(buf, sizeof(buf));
    void *asset_data = NULL;

    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(NULL, buf, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(ctx->allocator, NULL, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(ctx->allocator, buf, total, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(ctx->allocator, buf, LOADER_SKINNED_MESH_HEADER_SIZE - U32_ONE, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t corrupt[1024] = {0};
    memcpy(corrupt, buf, total);
    corrupt[LOADER_SKINNED_MESH_HEADER_OFF_MAGIC] = (uint8_t)'Z';
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    uint32_t bad_version = 42U;
    memcpy(corrupt + LOADER_SKINNED_MESH_HEADER_OFF_VERSION, &bad_version, sizeof(bad_version));
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    float bad_weight = 0.5f;
    size_t w_off = LOADER_SKINNED_MESH_HEADER_SIZE + sizeof(Vec3) + sizeof(Vec3) + sizeof(Vec2) + SKINNED_MESH_MAX_INFLUENCES;
    memcpy(corrupt + w_off, &bad_weight, sizeof(float));
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    uint32_t bad_idx = TEST_LOADER_SKINNED_MESH_VERTICES + 10U;
    size_t idx_off = LOADER_SKINNED_MESH_HEADER_SIZE + (size_t)TEST_LOADER_SKINNED_MESH_VERTICES * LOADER_SKINNED_MESH_VERTEX_DISK_SIZE;
    memcpy(corrupt + idx_off, &bad_idx, sizeof(uint32_t));
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_unload(NULL, (void *)0x1), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skinned_mesh_unload(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_loader_skinned_mesh_oom_sweep(TestCaseContext *ctx)
{
    uint8_t buf[1024] = {0};
    size_t total = build_valid_skinned_mesh_bytes(buf, sizeof(buf));

    for (size_t fail_idx = SIZE_ZERO; fail_idx < 4U; fail_idx += SIZE_ONE) {
        FailingAllocator failer = {0};
        Allocator *failing = NULL;
        TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, fail_idx, true, &failing));

        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;
        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, failing, &tracked));

        void *asset_data = NULL;
        EngineResult res = loader_skinned_mesh_load(tracked, buf, total, &asset_data);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, loader_skinned_mesh_unload(tracked, asset_data));
        }
        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }
}

static const TestCaseDesc SKINNED_MESH_CASES[] = {
    { TEST_LOADER_SKINNED_MESH_CASE_NOMINAL, test_loader_skinned_mesh_nominal_and_leak },
    { TEST_LOADER_SKINNED_MESH_CASE_GUARDS, test_loader_skinned_mesh_corrupt_and_guards },
    { TEST_LOADER_SKINNED_MESH_CASE_OOM, test_loader_skinned_mesh_oom_sweep }
};

void test_loader_skinned_mesh_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_SKINNED_MESH_SUITE;
    suite.cases = SKINNED_MESH_CASES;
    suite.case_count = sizeof(SKINNED_MESH_CASES) / sizeof(SKINNED_MESH_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
