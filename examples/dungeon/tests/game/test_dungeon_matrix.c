#include "game/test_dungeon_matrix.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_matrix.h"
#include "game/test_dungeon_matrix_defs.h"

static void test_dungeon_matrix_init_and_bounds(TestCaseContext *ctx)
{
    DungeonMatrix matrix = {0};
    TEST_CHECK_OK(ctx, dungeon_matrix_init(&matrix, DUNGEON_TILE_WALL));
    TEST_CHECK_U32_EQ(ctx, matrix.width, DUNGEON_GRID_WIDTH);
    TEST_CHECK_U32_EQ(ctx, matrix.height, DUNGEON_GRID_HEIGHT);

    TEST_CHECK_TRUE(ctx, dungeon_matrix_in_bounds(&matrix, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO));
    TEST_CHECK_TRUE(ctx, dungeon_matrix_in_bounds(&matrix, DUNGEON_GRID_WIDTH - DUNGEON_U32_ONE, DUNGEON_GRID_HEIGHT - DUNGEON_U32_ONE));
    TEST_CHECK_FALSE(ctx, dungeon_matrix_in_bounds(&matrix, TEST_MATRIX_OUT_OF_BOUNDS_COL, TEST_MATRIX_SAMPLE_ROW));
    TEST_CHECK_FALSE(ctx, dungeon_matrix_in_bounds(&matrix, TEST_MATRIX_SAMPLE_COL, TEST_MATRIX_OUT_OF_BOUNDS_ROW));
    TEST_CHECK_FALSE(ctx, dungeon_matrix_in_bounds(NULL, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO));

    TEST_CHECK_OK(ctx, dungeon_matrix_clear(&matrix, DUNGEON_TILE_FLOOR));
    uint32_t tile_value = DUNGEON_TILE_EMPTY;
    TEST_CHECK_OK(ctx, dungeon_matrix_get(&matrix, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO, &tile_value));
    TEST_CHECK_U32_EQ(ctx, tile_value, DUNGEON_TILE_FLOOR);
}

static void test_dungeon_matrix_get_set_and_coords(TestCaseContext *ctx)
{
    DungeonMatrix matrix = {0};
    TEST_CHECK_OK(ctx, dungeon_matrix_init(&matrix, DUNGEON_TILE_WALL));
    TEST_CHECK_OK(ctx, dungeon_matrix_set(&matrix, TEST_MATRIX_SAMPLE_COL, TEST_MATRIX_SAMPLE_ROW, DUNGEON_TILE_CHEST));

    uint32_t tile_val = DUNGEON_TILE_EMPTY;
    TEST_CHECK_OK(ctx, dungeon_matrix_get(&matrix, TEST_MATRIX_SAMPLE_COL, TEST_MATRIX_SAMPLE_ROW, &tile_val));
    TEST_CHECK_U32_EQ(ctx, tile_val, DUNGEON_TILE_CHEST);

    float world_x = DUNGEON_F32_ZERO;
    float world_y = DUNGEON_F32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_matrix_tile_to_world(TEST_MATRIX_SAMPLE_COL, TEST_MATRIX_SAMPLE_ROW, &world_x, &world_y));
    TEST_CHECK_TRUE(ctx, world_x == TEST_MATRIX_SAMPLE_WORLD_X);
    TEST_CHECK_TRUE(ctx, world_y == TEST_MATRIX_SAMPLE_WORLD_Y);

    uint32_t grid_x = DUNGEON_U32_ZERO;
    uint32_t grid_y = DUNGEON_U32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_matrix_world_to_tile(world_x, world_y, &grid_x, &grid_y));
    TEST_CHECK_U32_EQ(ctx, grid_x, TEST_MATRIX_SAMPLE_COL);
    TEST_CHECK_U32_EQ(ctx, grid_y, TEST_MATRIX_SAMPLE_ROW);

    TEST_CHECK_FALSE(ctx, dungeon_matrix_is_solid_at_world(&matrix, world_x, world_y));
    TEST_CHECK_TRUE(ctx, dungeon_matrix_is_solid_at_world(&matrix, DUNGEON_TILE_HALF_SIZE_PIXELS, DUNGEON_TILE_HALF_SIZE_PIXELS));
}

static void test_dungeon_matrix_invalid_args(TestCaseContext *ctx)
{
    DungeonMatrix matrix = {0};
    uint32_t tile = DUNGEON_TILE_EMPTY;
    float world_coord = DUNGEON_F32_ZERO;
    uint32_t grid_coord = DUNGEON_U32_ZERO;

    TEST_CHECK_RESULT(ctx, dungeon_matrix_init(NULL, DUNGEON_TILE_WALL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_matrix_clear(NULL, DUNGEON_TILE_WALL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_matrix_get(NULL, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO, &tile), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_matrix_get(&matrix, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_matrix_set(NULL, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO, DUNGEON_TILE_WALL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_matrix_tile_to_world(DUNGEON_U32_ZERO, DUNGEON_U32_ZERO, NULL, &world_coord), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_matrix_world_to_tile(world_coord, world_coord, NULL, &grid_coord), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_matrix_cases[] = {
    {TEST_CASE_DUNGEON_MATRIX_INIT_BOUNDS, test_dungeon_matrix_init_and_bounds},
    {TEST_CASE_DUNGEON_MATRIX_GET_SET_COORDS, test_dungeon_matrix_get_set_and_coords},
    {TEST_CASE_DUNGEON_MATRIX_INVALID_ARGS, test_dungeon_matrix_invalid_args}};

void test_dungeon_matrix_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_MATRIX_SUITE_NAME;
    suite.cases = k_dungeon_matrix_cases;
    suite.case_count = sizeof(k_dungeon_matrix_cases) / sizeof(k_dungeon_matrix_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
