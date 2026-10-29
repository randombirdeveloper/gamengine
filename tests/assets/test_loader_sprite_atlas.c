#include "assets/test_loader_sprite_atlas.h"
#include <stddef.h>
#include <string.h>
#include "assets/loader_sprite_atlas.h"
#include "assets/test_loader_sprite_atlas_defs.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_sprite_atlas_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    size_t regions_bytes = (size_t)TEST_SPRITE_REGION_COUNT * sizeof(SpriteAtlasRegion);
    size_t total_bytes = SPRITE_ATLAS_HEADER_SIZE + regions_bytes;

    uint8_t buffer[TEST_SPRITE_BUFFER_CAP];
    memset(buffer, (int)SPRITE_ATLAS_INDEX_ZERO, sizeof(buffer));

    uint32_t magic = SPRITE_ATLAS_MAGIC;
    uint32_t version = SPRITE_ATLAS_VERSION_1;
    uint32_t w = TEST_SPRITE_ATLAS_W;
    uint32_t h = TEST_SPRITE_ATLAS_H;
    uint32_t name_len = (uint32_t)strlen(TEST_SPRITE_TEX_NAME);
    uint32_t count = TEST_SPRITE_REGION_COUNT;

    memcpy(&buffer[SPRITE_ATLAS_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&buffer[SPRITE_ATLAS_OFFSET_VERSION], &version, sizeof(uint32_t));
    memcpy(&buffer[SPRITE_ATLAS_OFFSET_WIDTH], &w, sizeof(uint32_t));
    memcpy(&buffer[SPRITE_ATLAS_OFFSET_HEIGHT], &h, sizeof(uint32_t));
    memcpy(&buffer[SPRITE_ATLAS_OFFSET_NAME_LEN], &name_len, sizeof(uint32_t));
    memcpy(&buffer[SPRITE_ATLAS_OFFSET_COUNT], &count, sizeof(uint32_t));
    memcpy(&buffer[SPRITE_ATLAS_OFFSET_TEXTURE_NAME], TEST_SPRITE_TEX_NAME, (size_t)name_len);

    SpriteAtlasRegion r0 = {0};
    asset_string_copy(r0.name, sizeof(r0.name), TEST_SPRITE_HERO_NAME, strlen(TEST_SPRITE_HERO_NAME));
    r0.name_hash = hash_fnv1a64_string_view(string_view_from_cstr(TEST_SPRITE_HERO_NAME));
    r0.width = TEST_SPRITE_HERO_W;
    r0.height = TEST_SPRITE_HERO_H;
    r0.u_max = SPRITE_ATLAS_FLOAT_ONE;
    r0.v_max = SPRITE_ATLAS_FLOAT_ONE;

    SpriteAtlasRegion r1 = {0};
    asset_string_copy(r1.name, sizeof(r1.name), TEST_SPRITE_ENEMY_NAME, strlen(TEST_SPRITE_ENEMY_NAME));
    r1.name_hash = hash_fnv1a64_string_view(string_view_from_cstr(TEST_SPRITE_ENEMY_NAME));
    r1.width = TEST_SPRITE_ENEMY_W;
    r1.height = TEST_SPRITE_ENEMY_H;
    r1.u_max = SPRITE_ATLAS_FLOAT_HALF;
    r1.v_max = SPRITE_ATLAS_FLOAT_HALF;

    memcpy(&buffer[SPRITE_ATLAS_HEADER_SIZE], &r0, sizeof(SpriteAtlasRegion));
    memcpy(&buffer[SPRITE_ATLAS_HEADER_SIZE + sizeof(SpriteAtlasRegion)], &r1, sizeof(SpriteAtlasRegion));

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_sprite_atlas_load(tracked, buffer, total_bytes, &asset_data));
    TEST_CHECK_NOT_NULL(ctx, asset_data);

    AssetSpriteAtlas *atlas = (AssetSpriteAtlas *)asset_data;
    TEST_CHECK_U32_EQ(ctx, atlas->atlas_width, TEST_SPRITE_ATLAS_W);
    TEST_CHECK_U32_EQ(ctx, atlas->atlas_height, TEST_SPRITE_ATLAS_H);
    TEST_CHECK_U32_EQ(ctx, atlas->region_count, TEST_SPRITE_REGION_COUNT);

    const SpriteAtlasRegion *found = NULL;
    TEST_CHECK_OK(ctx, loader_sprite_atlas_find_region(atlas, string_view_from_cstr(TEST_SPRITE_HERO_NAME), &found));
    TEST_CHECK_NOT_NULL(ctx, found);
    TEST_CHECK_FLOAT_NEAR(ctx, found->width, TEST_SPRITE_HERO_W, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, loader_sprite_atlas_find_region(atlas, string_view_from_cstr(TEST_SPRITE_ENEMY_NAME), &found));
    TEST_CHECK_NOT_NULL(ctx, found);
    TEST_CHECK_FLOAT_NEAR(ctx, found->width, TEST_SPRITE_ENEMY_W, MATH_EPSILON_F32);

    TEST_CHECK_RESULT(ctx, loader_sprite_atlas_find_region(atlas, string_view_from_cstr(TEST_SPRITE_NONEXIST_NAME), &found),
                      ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, loader_sprite_atlas_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_sprite_atlas_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vt = {0};
    TEST_CHECK_OK(ctx, loader_sprite_atlas_create_vtable(&vt));
    TEST_CHECK_TRUE(ctx, vt.can_hot_reload());
    TEST_CHECK_U32_EQ(ctx, vt.asset_type, ASSET_TYPE_SPRITE_ATLAS);

    void *out = NULL;
    TEST_CHECK_RESULT(ctx, loader_sprite_atlas_load(NULL, NULL, (size_t)TEST_SPRITE_ZERO_U32, &out),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t short_buf[SPRITE_ATLAS_HEADER_SIZE - SPRITE_ATLAS_BYTE_OFFSET_1];
    memset(short_buf, (int)SPRITE_ATLAS_INDEX_ZERO, sizeof(short_buf));
    TEST_CHECK_RESULT(ctx, loader_sprite_atlas_load(ctx->allocator, short_buf, sizeof(short_buf), &out),
                      ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    uint8_t bad_magic[SPRITE_ATLAS_HEADER_SIZE];
    memset(bad_magic, (int)SPRITE_ATLAS_INDEX_ZERO, sizeof(bad_magic));
    TEST_CHECK_RESULT(ctx, loader_sprite_atlas_load(ctx->allocator, bad_magic, sizeof(bad_magic), &out),
                      ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
}

static const TestCaseDesc LOADER_SPRITE_CASES[] = {
    { TEST_LOADER_SPRITE_CASE_NOMINAL, test_loader_sprite_atlas_nominal_and_leak },
    { TEST_LOADER_SPRITE_CASE_CORRUPT, test_loader_sprite_atlas_corrupt_and_guards }
};

void test_loader_sprite_atlas_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_LOADER_SPRITE_ATLAS_SUITE,
        .cases = LOADER_SPRITE_CASES,
        .case_count = sizeof(LOADER_SPRITE_CASES) / sizeof(LOADER_SPRITE_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
