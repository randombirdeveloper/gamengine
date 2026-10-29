#include "assets/test_loader_texture.h"
#include <stddef.h>
#include <string.h>
#include "assets/loader_texture.h"
#include "assets/test_loader_texture_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_texture_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    uint8_t buffer[TEST_TEX_TOTAL_BYTES];
    memset(buffer, (int)TEST_TEX_PIXEL_VAL, sizeof(buffer));

    uint32_t magic = TEXTURE_HEADER_MAGIC;
    uint32_t w = TEST_TEX_WIDTH;
    uint32_t h = TEST_TEX_HEIGHT;
    uint32_t c = TEST_TEX_CHANNELS;

    memcpy(&buffer[TEXTURE_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&buffer[TEXTURE_OFFSET_WIDTH], &w, sizeof(uint32_t));
    memcpy(&buffer[TEXTURE_OFFSET_HEIGHT], &h, sizeof(uint32_t));
    memcpy(&buffer[TEXTURE_OFFSET_CHANNELS], &c, sizeof(uint32_t));

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_texture_load(tracked, buffer, sizeof(buffer), &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetTexture *tex = (AssetTexture *)asset_data;
    TEST_CHECK_U32_EQ(ctx, tex->width, TEST_TEX_WIDTH);
    TEST_CHECK_U32_EQ(ctx, tex->height, TEST_TEX_HEIGHT);
    TEST_CHECK_U32_EQ(ctx, tex->channels, TEST_TEX_CHANNELS);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tex->pixel_bytes, (uint64_t)TEST_TEX_PIXEL_BYTES);
    TEST_CHECK_TRUE(ctx, tex->pixels != NULL);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)tex->pixels[TEXTURE_INDEX_ZERO], TEST_TEX_PIXEL_VAL);

    TEST_CHECK_OK(ctx, loader_texture_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_texture_corrupt_and_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_texture_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_TEXTURE);
    TEST_CHECK_TRUE(ctx, loader_texture_can_hot_reload());

    uint8_t buffer[TEST_TEX_TOTAL_BYTES];
    memset(buffer, (int)TEST_TEX_PIXEL_VAL, sizeof(buffer));

    uint32_t bad_magic = TEST_TEX_CORRUPT_MAGIC;
    memcpy(&buffer[TEXTURE_OFFSET_MAGIC], &bad_magic, sizeof(uint32_t));

    void *dummy = NULL;
    TEST_CHECK_RESULT(ctx, loader_texture_load(tracked, buffer, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(ctx, loader_texture_load(tracked, buffer, TEXTURE_OFFSET_WIDTH, &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(ctx, loader_texture_load(NULL, buffer, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_texture_load(tracked, NULL, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_texture_load(tracked, buffer, sizeof(buffer), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_texture_unload(NULL, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_texture_unload(tracked, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_texture_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc LOADER_TEXTURE_CASES[] = {
    { TEST_LOADER_TEXTURE_CASE_NOMINAL, test_loader_texture_nominal_and_leak },
    { TEST_LOADER_TEXTURE_CASE_GUARDS, test_loader_texture_corrupt_and_guards }
};

void test_loader_texture_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_TEXTURE_SUITE_NAME;
    suite.cases = LOADER_TEXTURE_CASES;
    suite.case_count = sizeof(LOADER_TEXTURE_CASES) / sizeof(LOADER_TEXTURE_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
