#include "game/test_dungeon_floor.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_floor.h"
#include "game/test_dungeon_floor_defs.h"

static void test_floor_lifecycle_and_advance(TestCaseContext *ctx)
{
    DungeonFloor floor;
    TEST_CHECK_OK(ctx, dungeon_floor_init(&floor));
    TEST_CHECK_U32_EQ(ctx, floor.current_floor, DUNGEON_FLOOR_START);
    TEST_CHECK_U32_EQ(ctx, floor.current_biome, DUNGEON_BIOME_CATACOMBS);
    TEST_CHECK_FLOAT_NEAR(ctx, floor.difficulty_multiplier, 1.0f, TEST_FLOOR_EPSILON);
    TEST_CHECK_FALSE(ctx, dungeon_floor_is_boss_floor(&floor));

    uint32_t wall_col = 0U;
    uint32_t floor_col = 0U;
    TEST_CHECK_OK(ctx, dungeon_floor_get_colors(&floor, &wall_col, &floor_col));
    TEST_CHECK_U32_EQ(ctx, wall_col, DUNGEON_HEX_CATACOMBS_WALL);
    TEST_CHECK_U32_EQ(ctx, floor_col, DUNGEON_HEX_CATACOMBS_FLOOR);

    for (uint32_t i = 0U; i < TEST_FLOOR_ADVANCE_COUNT; ++i) {
        TEST_CHECK_OK(ctx, dungeon_floor_advance(&floor));
    }
    TEST_CHECK_U32_EQ(ctx, floor.current_floor, DUNGEON_FLOOR_START + TEST_FLOOR_ADVANCE_COUNT);
    TEST_CHECK_U32_EQ(ctx, floor.current_biome, DUNGEON_BIOME_INFERNO);
    TEST_CHECK_TRUE(ctx, floor.difficulty_multiplier > 1.0f);

    TEST_CHECK_OK(ctx, dungeon_floor_get_colors(&floor, &wall_col, &floor_col));
    TEST_CHECK_U32_EQ(ctx, wall_col, DUNGEON_HEX_INFERNO_WALL);
    TEST_CHECK_U32_EQ(ctx, floor_col, DUNGEON_HEX_INFERNO_FLOOR);
}

static void test_floor_invalid_args(TestCaseContext *ctx)
{
    uint32_t wall_col = 0U;
    uint32_t floor_col = 0U;
    TEST_CHECK_RESULT(ctx, dungeon_floor_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_floor_advance(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_floor_get_colors(NULL, &wall_col, &floor_col), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, dungeon_floor_is_boss_floor(NULL));

    DungeonFloor floor;
    TEST_CHECK_OK(ctx, dungeon_floor_init(&floor));
    TEST_CHECK_RESULT(ctx, dungeon_floor_get_colors(&floor, NULL, &floor_col), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_floor_get_colors(&floor, &wall_col, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_floor_cases[] = {
    {TEST_CASE_DUNGEON_FLOOR_ADVANCE, test_floor_lifecycle_and_advance},
    {TEST_CASE_DUNGEON_FLOOR_INVALID, test_floor_invalid_args}};

void test_dungeon_floor_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_FLOOR_SUITE_NAME;
    suite.cases = k_dungeon_floor_cases;
    suite.case_count = sizeof(k_dungeon_floor_cases) / sizeof(k_dungeon_floor_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
