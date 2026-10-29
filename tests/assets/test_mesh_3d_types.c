#include "assets/test_mesh_3d_types.h"
#include <string.h>
#include "assets/mesh_3d_types.h"
#include "assets/test_mesh_3d_types_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_mesh_3d_types_lifecycle(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    AssetMesh3D mesh = {0};
    TEST_CHECK_OK(ctx, mesh_3d_init(&mesh, tracked, TEST_MESH_V_COUNT, TEST_MESH_I_COUNT));
    TEST_CHECK_TRUE(ctx, mesh.vertices != NULL);
    TEST_CHECK_TRUE(ctx, mesh.indices != NULL);
    TEST_CHECK_U32_EQ(ctx, mesh.vertex_count, TEST_MESH_V_COUNT);
    TEST_CHECK_U32_EQ(ctx, mesh.index_count, TEST_MESH_I_COUNT);

    TEST_CHECK_OK(ctx, mesh_3d_cleanup(&mesh));
    TEST_CHECK_TRUE(ctx, mesh.vertices == NULL);
    TEST_CHECK_TRUE(ctx, mesh.indices == NULL);
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);

    AssetMaterial3D mat = {0};
    TEST_CHECK_OK(ctx, material_3d_init(&mat));
    TEST_CHECK_FLOAT_NEAR(ctx, mat.albedo_factor.w, MESH_3D_FLOAT_ONE, TEST_MESH_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, mat.roughness_factor, MESH_3D_FLOAT_ONE, TEST_MESH_EPSILON);

    AssetCubemap cube = {0};
    TEST_CHECK_OK(ctx, cubemap_init(&cube, TEST_CUBEMAP_FACE_RES));
    TEST_CHECK_U32_EQ(ctx, cube.face_resolution, TEST_CUBEMAP_FACE_RES);
    TEST_CHECK_U32_EQ(ctx, cube.mip_levels, MESH_3D_U32_ONE);
}

static void test_mesh_3d_types_guards(TestCaseContext *ctx)
{
    AssetMesh3D mesh = {0};
    TEST_CHECK_RESULT(ctx, mesh_3d_init(NULL, ctx->allocator, TEST_MESH_V_COUNT, TEST_MESH_I_COUNT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_init(&mesh, NULL, TEST_MESH_V_COUNT, TEST_MESH_I_COUNT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_init(&mesh, ctx->allocator, MESH_3D_U32_ZERO, TEST_MESH_I_COUNT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mesh_3d_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, material_3d_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    AssetCubemap cube = {0};
    TEST_CHECK_RESULT(ctx, cubemap_init(NULL, TEST_CUBEMAP_FACE_RES), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, cubemap_init(&cube, MESH_3D_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc MESH_3D_TYPES_CASES[] = {
    { TEST_MESH_3D_TYPES_CASE_LIFECYCLE, test_mesh_3d_types_lifecycle },
    { TEST_MESH_3D_TYPES_CASE_GUARDS, test_mesh_3d_types_guards }
};

void test_mesh_3d_types_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MESH_3D_TYPES_SUITE_NAME;
    suite.cases = MESH_3D_TYPES_CASES;
    suite.case_count = sizeof(MESH_3D_TYPES_CASES) / sizeof(MESH_3D_TYPES_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
