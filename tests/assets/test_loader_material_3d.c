#include "assets/test_loader_material_3d.h"
#include <string.h>
#include "assets/loader_material_3d.h"
#include "assets/test_loader_material_3d_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_material_3d_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    Material3DHeaderDisk hdr = {0};
    memcpy(hdr.magic, MATERIAL_3D_MAGIC, MATERIAL_3D_MAGIC_LEN);
    hdr.version = MATERIAL_3D_FORMAT_VERSION;
    hdr.albedo_factor = vec4_create(MESH_3D_FLOAT_ONE, MESH_3D_FLOAT_ZERO, MESH_3D_FLOAT_ZERO, MESH_3D_FLOAT_ONE);
    hdr.metallic_factor = MESH_3D_FLOAT_ONE;
    hdr.roughness_factor = MESH_3D_FLOAT_ZERO;
    hdr.emissive_factor = vec3_create(MESH_3D_FLOAT_ZERO, MESH_3D_FLOAT_ZERO, MESH_3D_FLOAT_ZERO);
    hdr.alpha_cutout = MESH_3D_U32_ONE;
    hdr.alpha_cutoff = MESH_3D_DEFAULT_CUTOFF;

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_material_3d_load(tracked, (const uint8_t *)&hdr, sizeof(hdr), &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetMaterial3D *mat = (AssetMaterial3D *)asset_data;
    TEST_CHECK_FLOAT_NEAR(ctx, mat->albedo_factor.x, MESH_3D_FLOAT_ONE, TEST_LOADER_MAT_3D_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, mat->metallic_factor, MESH_3D_FLOAT_ONE, TEST_LOADER_MAT_3D_EPSILON);
    TEST_CHECK_TRUE(ctx, mat->alpha_cutout);

    TEST_CHECK_OK(ctx, loader_material_3d_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_material_3d_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_material_3d_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_MATERIAL_3D);
    TEST_CHECK_TRUE(ctx, loader_material_3d_can_hot_reload());

    Material3DHeaderDisk hdr = {0};
    void *asset_data = NULL;
    TEST_CHECK_RESULT(ctx, loader_material_3d_load(NULL, (const uint8_t *)&hdr, sizeof(hdr), &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_material_3d_load(ctx->allocator, NULL, sizeof(hdr), &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_material_3d_load(ctx->allocator, (const uint8_t *)&hdr, sizeof(hdr), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_material_3d_load(ctx->allocator, (const uint8_t *)&hdr, (size_t)MESH_3D_U32_ZERO, &asset_data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    memcpy(hdr.magic, MATERIAL_3D_MAGIC, MATERIAL_3D_MAGIC_LEN);
    hdr.version = TEST_LOADER_MAT_3D_BAD_VERSION;
    TEST_CHECK_RESULT(ctx, loader_material_3d_load(ctx->allocator, (const uint8_t *)&hdr, sizeof(hdr), &asset_data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    TEST_CHECK_RESULT(ctx, loader_material_3d_unload(NULL, &hdr), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_material_3d_unload(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_material_3d_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc LOADER_MAT_3D_CASES[] = {
    { TEST_LOADER_MAT_3D_CASE_NOMINAL, test_loader_material_3d_nominal_and_leak },
    { TEST_LOADER_MAT_3D_CASE_GUARDS, test_loader_material_3d_corrupt_and_guards }
};

void test_loader_material_3d_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_MAT_3D_SUITE_NAME;
    suite.cases = LOADER_MAT_3D_CASES;
    suite.case_count = sizeof(LOADER_MAT_3D_CASES) / sizeof(LOADER_MAT_3D_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
