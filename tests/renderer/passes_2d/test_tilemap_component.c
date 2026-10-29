#include "renderer/passes_2d/test_tilemap_component.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/passes_2d/test_tilemap_component_defs.h"
#include "renderer/passes_2d/tilemap_component.h"

static void test_tilemap_comp_init_and_tiles(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    TilemapComponent comp = {0};
    TEST_CHECK_OK(ctx, tilemap_component_init(&comp, tracked, TEST_TC_MAP_W, TEST_TC_MAP_H,
                                              TEST_TC_TILE_W, TEST_TC_TILE_H, TEST_TC_CHUNK_SIZE, TEST_TC_LAYERS));

    TEST_CHECK_U32_EQ(ctx, comp.chunks_x, 2U);
    TEST_CHECK_U32_EQ(ctx, comp.chunks_y, 2U);
    TEST_CHECK_U32_EQ(ctx, comp.chunk_count, 4U);

    bool dirty = false;
    TEST_CHECK_OK(ctx, tilemap_component_is_chunk_dirty(&comp, 0U, &dirty));
    TEST_CHECK_TRUE(ctx, dirty);

    TEST_CHECK_OK(ctx, tilemap_component_clear_chunk_dirty(&comp, TEST_TC_CHUNK_1_1_IDX));
    TEST_CHECK_OK(ctx, tilemap_component_is_chunk_dirty(&comp, TEST_TC_CHUNK_1_1_IDX, &dirty));
    TEST_CHECK_FALSE(ctx, dirty);

    TEST_CHECK_OK(ctx, tilemap_component_set_tile(&comp, TEST_TC_LAYER_1, TEST_TC_SET_X, TEST_TC_SET_Y, TEST_TC_SAMPLE_TILE));
    TEST_CHECK_OK(ctx, tilemap_component_is_chunk_dirty(&comp, TEST_TC_CHUNK_1_1_IDX, &dirty));
    TEST_CHECK_TRUE(ctx, dirty);

    uint32_t read_tile = 0U;
    TEST_CHECK_OK(ctx, tilemap_component_get_tile(&comp, TEST_TC_LAYER_1, TEST_TC_SET_X, TEST_TC_SET_Y, &read_tile));
    TEST_CHECK_U32_EQ(ctx, read_tile, TEST_TC_SAMPLE_TILE);

    TEST_CHECK_RESULT(ctx, tilemap_component_set_tile(&comp, TEST_TC_LAYER_1, 999U, 0U, 1U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, tilemap_component_get_tile(&comp, TEST_TC_LAYER_1, 999U, 0U, &read_tile), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, tilemap_component_cleanup(&comp));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_tilemap_comp_chunks_and_bounds(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    TilemapComponent comp = {0};
    TEST_CHECK_OK(ctx, tilemap_component_init(&comp, tracked, TEST_TC_MAP_W, TEST_TC_MAP_H,
                                              TEST_TC_TILE_W, TEST_TC_TILE_H, TEST_TC_CHUNK_SIZE, TEST_TC_LAYERS));

    Transform3D tf = transform3d_identity();
    AABB3 bounds = {0};
    TEST_CHECK_OK(ctx, tilemap_component_get_chunk_bounds(&comp, &tf, 0U, 0U, &bounds));

    float chunk_span = (float)TEST_TC_CHUNK_SIZE * TEST_TC_TILE_W;
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.min.x, SPRITE_FLOAT_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.min.y, SPRITE_FLOAT_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.x, chunk_span, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.y, chunk_span, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, tilemap_component_get_chunk_bounds(&comp, &tf, 1U, 1U, &bounds));
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.min.x, chunk_span, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.min.y, chunk_span, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.x, chunk_span * 2.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.y, chunk_span * 2.0f, MATH_EPSILON_F32);

    TEST_CHECK_RESULT(ctx, tilemap_component_get_chunk_bounds(&comp, &tf, 99U, 0U, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, tilemap_component_cleanup(&comp));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc TILEMAP_COMP_CASES[] = {
    { TEST_TILEMAP_COMP_CASE_INIT_AND_TILES, test_tilemap_comp_init_and_tiles },
    { TEST_TILEMAP_COMP_CASE_CHUNKS_AND_BOUNDS, test_tilemap_comp_chunks_and_bounds }
};

void test_tilemap_component_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_TILEMAP_COMP_SUITE,
        .cases = TILEMAP_COMP_CASES,
        .case_count = sizeof(TILEMAP_COMP_CASES) / sizeof(TILEMAP_COMP_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
