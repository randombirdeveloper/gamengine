#include "game/test_dungeon_tile.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_tile.h"
#include "game/test_dungeon_tile_defs.h"

static void test_dungeon_tile_classification(TestCaseContext *ctx)
{
    TEST_CHECK_TRUE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_WALL));
    TEST_CHECK_TRUE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_EMPTY));
    TEST_CHECK_FALSE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_FLOOR));
    TEST_CHECK_FALSE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_CHEST));
    TEST_CHECK_FALSE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_DOOR));
    TEST_CHECK_FALSE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_SPAWN));
    TEST_CHECK_FALSE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_BOSS_ROOM));
    TEST_CHECK_FALSE(ctx, dungeon_tile_is_solid(DUNGEON_TILE_EXIT));

    TEST_CHECK_FALSE(ctx, dungeon_tile_is_walkable(DUNGEON_TILE_WALL));
    TEST_CHECK_TRUE(ctx, dungeon_tile_is_walkable(DUNGEON_TILE_FLOOR));
    TEST_CHECK_TRUE(ctx, dungeon_tile_is_walkable(DUNGEON_TILE_CHEST));
    TEST_CHECK_TRUE(ctx, dungeon_tile_is_walkable(DUNGEON_TILE_SPAWN));
    TEST_CHECK_TRUE(ctx, dungeon_tile_is_walkable(DUNGEON_TILE_BOSS_ROOM));
}

static void test_dungeon_tile_colors_and_names(TestCaseContext *ctx)
{
    Vec4 wall_color = dungeon_tile_get_color(DUNGEON_TILE_WALL);
    TEST_CHECK_TRUE(ctx, wall_color.x == DUNGEON_COLOR_BRICK_R);
    TEST_CHECK_TRUE(ctx, wall_color.y == DUNGEON_COLOR_BRICK_G);
    TEST_CHECK_TRUE(ctx, wall_color.z == DUNGEON_COLOR_BRICK_B);
    TEST_CHECK_TRUE(ctx, wall_color.w == DUNGEON_COLOR_BRICK_A);

    Vec4 floor_color = dungeon_tile_get_color(DUNGEON_TILE_FLOOR);
    TEST_CHECK_TRUE(ctx, floor_color.x == DUNGEON_COLOR_FLOOR_R);

    Vec4 chest_color = dungeon_tile_get_color(DUNGEON_TILE_CHEST);
    TEST_CHECK_TRUE(ctx, chest_color.x == DUNGEON_COLOR_GOLD_R);

    Vec4 invalid_color = dungeon_tile_get_color(TEST_TILE_INVALID_TYPE);
    TEST_CHECK_TRUE(ctx, invalid_color.w == DUNGEON_F32_ZERO);

    StringView wall_name = dungeon_tile_get_name(DUNGEON_TILE_WALL);
    TEST_CHECK_TRUE(ctx, string_view_equals(wall_name, string_view_from_cstr(DUNGEON_TILE_NAME_WALL)));

    StringView floor_name = dungeon_tile_get_name(DUNGEON_TILE_FLOOR);
    TEST_CHECK_TRUE(ctx, string_view_equals(floor_name, string_view_from_cstr(DUNGEON_TILE_NAME_FLOOR)));

    StringView invalid_name = dungeon_tile_get_name(TEST_TILE_INVALID_TYPE);
    TEST_CHECK_TRUE(ctx, string_view_equals(invalid_name, string_view_from_cstr(DUNGEON_TILE_NAME_UNKNOWN)));
}

static const TestCaseDesc k_dungeon_tile_cases[] = {
    {TEST_CASE_DUNGEON_TILE_CLASSIFICATION, test_dungeon_tile_classification},
    {TEST_CASE_DUNGEON_TILE_COLORS_AND_NAMES, test_dungeon_tile_colors_and_names}};

void test_dungeon_tile_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_TILE_SUITE_NAME;
    suite.cases = k_dungeon_tile_cases;
    suite.case_count = sizeof(k_dungeon_tile_cases) / sizeof(k_dungeon_tile_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
