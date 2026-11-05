#include "game/test_dungeon_minimap.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_minimap.h"
#include "game/test_dungeon_minimap_defs.h"

static void test_dungeon_minimap_reveal_and_explored(TestCaseContext *ctx)
{
    DungeonMinimap map = {0};
    TEST_CHECK_OK(ctx, dungeon_minimap_init(&map, TEST_MINIMAP_SCREEN_X, TEST_MINIMAP_SCREEN_Y, TEST_MINIMAP_SIZE));
    TEST_CHECK_FALSE(ctx, dungeon_minimap_is_explored(&map, TEST_MINIMAP_SAMPLE_TILE_X, TEST_MINIMAP_SAMPLE_TILE_Y));

    TEST_CHECK_OK(ctx, dungeon_minimap_reveal_around(&map, TEST_MINIMAP_SAMPLE_TILE_X, TEST_MINIMAP_SAMPLE_TILE_Y, TEST_MINIMAP_RADIUS));
    TEST_CHECK_TRUE(ctx, dungeon_minimap_is_explored(&map, TEST_MINIMAP_SAMPLE_TILE_X, TEST_MINIMAP_SAMPLE_TILE_Y));
    TEST_CHECK_TRUE(ctx, dungeon_minimap_is_explored(&map, TEST_MINIMAP_SAMPLE_TILE_X + DUNGEON_U32_ONE, TEST_MINIMAP_SAMPLE_TILE_Y));
    TEST_CHECK_FALSE(ctx, dungeon_minimap_is_explored(&map, TEST_MINIMAP_FAR_TILE_X, TEST_MINIMAP_FAR_TILE_Y));
}

static void test_dungeon_minimap_world_to_screen(TestCaseContext *ctx)
{
    DungeonMinimap map = {0};
    TEST_CHECK_OK(ctx, dungeon_minimap_init(&map, TEST_MINIMAP_SCREEN_X, TEST_MINIMAP_SCREEN_Y, TEST_MINIMAP_SIZE));

    Vec2 screen_pos = vec2_zero();
    TEST_CHECK_OK(ctx, dungeon_minimap_world_to_screen(&map, TEST_MINIMAP_SAMPLE_WORLD_X, TEST_MINIMAP_SAMPLE_WORLD_Y, &screen_pos));
    TEST_CHECK_TRUE(ctx, screen_pos.x >= TEST_MINIMAP_SCREEN_X);
    TEST_CHECK_TRUE(ctx, screen_pos.x <= (TEST_MINIMAP_SCREEN_X + TEST_MINIMAP_SIZE));
    TEST_CHECK_TRUE(ctx, screen_pos.y >= TEST_MINIMAP_SCREEN_Y);
    TEST_CHECK_TRUE(ctx, screen_pos.y <= (TEST_MINIMAP_SCREEN_Y + TEST_MINIMAP_SIZE));
}

static void test_dungeon_minimap_invalid_args(TestCaseContext *ctx)
{
    DungeonMinimap map = {0};
    Vec2 pos = vec2_zero();

    TEST_CHECK_RESULT(ctx, dungeon_minimap_init(NULL, TEST_MINIMAP_SCREEN_X, TEST_MINIMAP_SCREEN_Y, TEST_MINIMAP_SIZE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_minimap_init(&map, TEST_MINIMAP_SCREEN_X, TEST_MINIMAP_SCREEN_Y, DUNGEON_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_minimap_reveal_around(NULL, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO, DUNGEON_U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_minimap_world_to_screen(NULL, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, &pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_minimap_world_to_screen(&map, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FALSE(ctx, dungeon_minimap_is_explored(NULL, DUNGEON_U32_ZERO, DUNGEON_U32_ZERO));
}

static const TestCaseDesc k_dungeon_minimap_cases[] = {
    {TEST_CASE_DUNGEON_MINIMAP_REVEAL, test_dungeon_minimap_reveal_and_explored},
    {TEST_CASE_DUNGEON_MINIMAP_COORDS, test_dungeon_minimap_world_to_screen},
    {TEST_CASE_DUNGEON_MINIMAP_INVALID_ARGS, test_dungeon_minimap_invalid_args}};

void test_dungeon_minimap_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_MINIMAP_SUITE_NAME;
    suite.cases = k_dungeon_minimap_cases;
    suite.case_count = sizeof(k_dungeon_minimap_cases) / sizeof(k_dungeon_minimap_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
