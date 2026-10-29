#include "assets/test_loader_tilemap.h"
#include <stddef.h>
#include <string.h>
#include "assets/loader_tilemap.h"
#include "assets/test_loader_tilemap_defs.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_tilemap_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    size_t total_tiles = (size_t)TEST_TMAP_W * (size_t)TEST_TMAP_H * (size_t)TEST_TMAP_LAYERS;
    size_t tiles_bytes = total_tiles * sizeof(uint32_t);
    size_t total_bytes = TILEMAP_HEADER_SIZE + tiles_bytes;

    uint8_t buffer[TEST_TMAP_BUFFER_CAP];
    memset(buffer, (int)TILEMAP_INDEX_ZERO, sizeof(buffer));

    uint32_t magic = TILEMAP_HEADER_MAGIC;
    uint32_t version = TILEMAP_VERSION_1;
    uint32_t map_w = TEST_TMAP_W;
    uint32_t map_h = TEST_TMAP_H;
    float tile_w = TEST_TMAP_TILE_W;
    float tile_h = TEST_TMAP_TILE_H;
    uint32_t layers = TEST_TMAP_LAYERS;
    uint32_t name_len = (uint32_t)strlen(TEST_TMAP_TILESET_NAME);

    memcpy(&buffer[TILEMAP_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&buffer[TILEMAP_OFFSET_VERSION], &version, sizeof(uint32_t));
    memcpy(&buffer[TILEMAP_OFFSET_WIDTH], &map_w, sizeof(uint32_t));
    memcpy(&buffer[TILEMAP_OFFSET_HEIGHT], &map_h, sizeof(uint32_t));
    memcpy(&buffer[TILEMAP_OFFSET_TILE_W], &tile_w, sizeof(float));
    memcpy(&buffer[TILEMAP_OFFSET_TILE_H], &tile_h, sizeof(float));
    memcpy(&buffer[TILEMAP_OFFSET_LAYERS], &layers, sizeof(uint32_t));
    memcpy(&buffer[TILEMAP_OFFSET_NAME_LEN], &name_len, sizeof(uint32_t));
    memcpy(&buffer[TILEMAP_OFFSET_TILESET_NAME], TEST_TMAP_TILESET_NAME, (size_t)name_len);

    uint32_t *raw_tiles = (uint32_t *)&buffer[TILEMAP_HEADER_SIZE];
    size_t target_idx = ((size_t)TEST_TMAP_SAMPLE_LAYER * (size_t)TEST_TMAP_W * (size_t)TEST_TMAP_H) +
                        ((size_t)TEST_TMAP_SAMPLE_Y * (size_t)TEST_TMAP_W) + (size_t)TEST_TMAP_SAMPLE_X;
    raw_tiles[target_idx] = TEST_TMAP_SAMPLE_TILE_ID;

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_tilemap_load(tracked, buffer, total_bytes, &asset_data));
    TEST_CHECK_NOT_NULL(ctx, asset_data);

    AssetTilemap *map = (AssetTilemap *)asset_data;
    TEST_CHECK_U32_EQ(ctx, map->map_width, TEST_TMAP_W);
    TEST_CHECK_U32_EQ(ctx, map->map_height, TEST_TMAP_H);
    TEST_CHECK_FLOAT_NEAR(ctx, map->tile_width, TEST_TMAP_TILE_W, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, map->tile_height, TEST_TMAP_TILE_H, MATH_EPSILON_F32);
    TEST_CHECK_U32_EQ(ctx, map->layer_count, TEST_TMAP_LAYERS);

    uint32_t read_tile = 0U;
    TEST_CHECK_OK(ctx, loader_tilemap_get_tile(map, TEST_TMAP_SAMPLE_LAYER, TEST_TMAP_SAMPLE_X, TEST_TMAP_SAMPLE_Y, &read_tile));
    TEST_CHECK_U32_EQ(ctx, read_tile, TEST_TMAP_SAMPLE_TILE_ID);

    TEST_CHECK_RESULT(ctx, loader_tilemap_get_tile(map, TEST_TMAP_SAMPLE_LAYER, TEST_TMAP_OOB_X, TEST_TMAP_SAMPLE_Y, &read_tile),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, loader_tilemap_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_tilemap_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vt = {0};
    TEST_CHECK_OK(ctx, loader_tilemap_create_vtable(&vt));
    TEST_CHECK_TRUE(ctx, vt.can_hot_reload());
    TEST_CHECK_U32_EQ(ctx, vt.asset_type, ASSET_TYPE_TILEMAP);

    void *out = NULL;
    TEST_CHECK_RESULT(ctx, loader_tilemap_load(NULL, NULL, (size_t)TEST_TMAP_ZERO_U32, &out),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t short_buf[TILEMAP_HEADER_SIZE - TILEMAP_BYTE_OFFSET_1];
    memset(short_buf, (int)TILEMAP_INDEX_ZERO, sizeof(short_buf));
    TEST_CHECK_RESULT(ctx, loader_tilemap_load(ctx->allocator, short_buf, sizeof(short_buf), &out),
                      ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    uint8_t bad_magic[TILEMAP_HEADER_SIZE];
    memset(bad_magic, (int)TILEMAP_INDEX_ZERO, sizeof(bad_magic));
    TEST_CHECK_RESULT(ctx, loader_tilemap_load(ctx->allocator, bad_magic, sizeof(bad_magic), &out),
                      ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
}

static const TestCaseDesc LOADER_TILEMAP_CASES[] = {
    { TEST_LOADER_TILEMAP_CASE_NOMINAL, test_loader_tilemap_nominal_and_leak },
    { TEST_LOADER_TILEMAP_CASE_CORRUPT, test_loader_tilemap_corrupt_and_guards }
};

void test_loader_tilemap_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_LOADER_TILEMAP_SUITE,
        .cases = LOADER_TILEMAP_CASES,
        .case_count = sizeof(LOADER_TILEMAP_CASES) / sizeof(LOADER_TILEMAP_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
