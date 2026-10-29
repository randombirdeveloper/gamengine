#include "assets/test_loader_cubemap.h"
#include <string.h>
#include "assets/loader_cubemap.h"
#include "assets/test_loader_cubemap_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_cubemap_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    CubemapHeaderDisk hdr = {0};
    memcpy(hdr.magic, CUBEMAP_MAGIC, CUBEMAP_MAGIC_LEN);
    hdr.version = CUBEMAP_FORMAT_VERSION;
    hdr.face_resolution = TEST_LOADER_CUBEMAP_RES;
    hdr.mip_levels = TEST_LOADER_CUBEMAP_MIPS;
    hdr.format = TEST_LOADER_CUBEMAP_FMT;

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_cubemap_load(tracked, (const uint8_t *)&hdr, sizeof(hdr), &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetCubemap *cube = (AssetCubemap *)asset_data;
    TEST_CHECK_U32_EQ(ctx, cube->face_resolution, TEST_LOADER_CUBEMAP_RES);
    TEST_CHECK_U32_EQ(ctx, cube->mip_levels, TEST_LOADER_CUBEMAP_MIPS);

    TEST_CHECK_OK(ctx, loader_cubemap_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_cubemap_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_cubemap_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_CUBEMAP);
    TEST_CHECK_TRUE(ctx, loader_cubemap_can_hot_reload());

    CubemapHeaderDisk hdr = {0};
    void *asset_data = NULL;
    TEST_CHECK_RESULT(ctx, loader_cubemap_load(NULL, (const uint8_t *)&hdr, sizeof(hdr), &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_cubemap_load(ctx->allocator, NULL, sizeof(hdr), &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_cubemap_load(ctx->allocator, (const uint8_t *)&hdr, sizeof(hdr), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_cubemap_load(ctx->allocator, (const uint8_t *)&hdr, (size_t)MESH_3D_U32_ZERO, &asset_data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    memcpy(hdr.magic, CUBEMAP_MAGIC, CUBEMAP_MAGIC_LEN);
    hdr.version = TEST_LOADER_CUBEMAP_BAD_VERSION;
    TEST_CHECK_RESULT(ctx, loader_cubemap_load(ctx->allocator, (const uint8_t *)&hdr, sizeof(hdr), &asset_data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    hdr.version = CUBEMAP_FORMAT_VERSION;
    hdr.face_resolution = MESH_3D_U32_ZERO;
    TEST_CHECK_RESULT(ctx, loader_cubemap_load(ctx->allocator, (const uint8_t *)&hdr, sizeof(hdr), &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, loader_cubemap_unload(NULL, &hdr), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_cubemap_unload(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_cubemap_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc LOADER_CUBEMAP_CASES[] = {
    { TEST_LOADER_CUBEMAP_CASE_NOMINAL, test_loader_cubemap_nominal_and_leak },
    { TEST_LOADER_CUBEMAP_CASE_GUARDS, test_loader_cubemap_corrupt_and_guards }
};

void test_loader_cubemap_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_CUBEMAP_SUITE_NAME;
    suite.cases = LOADER_CUBEMAP_CASES;
    suite.case_count = sizeof(LOADER_CUBEMAP_CASES) / sizeof(LOADER_CUBEMAP_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
