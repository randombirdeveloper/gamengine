#include "game/test_dungeon_wall.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/dungeon_wall.h"
#include "game/test_dungeon_wall_defs.h"

static void test_wall_lifecycle_and_damage(TestCaseContext *ctx)
{
    DungeonWallSystem sys;
    TEST_CHECK_OK(ctx, dungeon_wall_system_init(&sys));
    TEST_CHECK_U32_EQ(ctx, sys.count, DUNGEON_WALL_ZERO_U32);

    TEST_CHECK_OK(ctx, dungeon_wall_system_add(&sys, TEST_WALL_X_COORD, TEST_WALL_Y_COORD, true));
    TEST_CHECK_U32_EQ(ctx, sys.count, DUNGEON_WALL_ONE_U32);

    const DungeonDestructibleWall *wall = NULL;
    TEST_CHECK_OK(ctx, dungeon_wall_system_find(&sys, TEST_WALL_X_COORD, TEST_WALL_Y_COORD, &wall));
    TEST_CHECK_NOT_NULL(ctx, wall);
    TEST_CHECK_U32_EQ(ctx, wall->health, DUNGEON_WALL_HP_MAX);
    TEST_CHECK_TRUE(ctx, wall->state == DUNGEON_WALL_STATE_INTACT);

    bool destroyed = false;
    TEST_CHECK_OK(ctx, dungeon_wall_system_hit(&sys, TEST_WALL_X_COORD, TEST_WALL_Y_COORD, &destroyed));
    TEST_CHECK_FALSE(ctx, destroyed);
    TEST_CHECK_U32_EQ(ctx, wall->health, DUNGEON_WALL_HP_CRACKED);
    TEST_CHECK_TRUE(ctx, wall->state == DUNGEON_WALL_STATE_DAMAGED);

    TEST_CHECK_OK(ctx, dungeon_wall_system_hit(&sys, TEST_WALL_X_COORD, TEST_WALL_Y_COORD, &destroyed));
    TEST_CHECK_FALSE(ctx, destroyed);
    TEST_CHECK_U32_EQ(ctx, wall->health, DUNGEON_WALL_HP_CRUMBLING);
    TEST_CHECK_TRUE(ctx, wall->state == DUNGEON_WALL_STATE_CRUMBLING);

    TEST_CHECK_OK(ctx, dungeon_wall_system_hit(&sys, TEST_WALL_X_COORD, TEST_WALL_Y_COORD, &destroyed));
    TEST_CHECK_TRUE(ctx, destroyed);
    TEST_CHECK_U32_EQ(ctx, wall->health, DUNGEON_WALL_HP_DESTROYED);
    TEST_CHECK_TRUE(ctx, wall->state == DUNGEON_WALL_STATE_BROKEN);
}

static void test_wall_pulse_calc(TestCaseContext *ctx)
{
    float b = 0.0f;
    TEST_CHECK_OK(ctx, dungeon_wall_system_calc_pulse(TEST_WALL_PULSE_TIME, &b));
    TEST_CHECK_TRUE(ctx, b >= DUNGEON_WALL_PULSE_MIN && b <= DUNGEON_WALL_PULSE_MAX);
}

static void test_wall_invalid_args(TestCaseContext *ctx)
{
    bool destroyed = false;
    const DungeonDestructibleWall *wall = NULL;

    TEST_CHECK_RESULT(ctx, dungeon_wall_system_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_wall_system_add(NULL, 1U, 1U, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_wall_system_hit(NULL, 1U, 1U, &destroyed), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_wall_system_calc_pulse(0.0f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_wall_system_find(NULL, 1U, 1U, &wall), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_wall_cases[] = {
    {TEST_CASE_DUNGEON_WALL_LIFECYCLE, test_wall_lifecycle_and_damage},
    {TEST_CASE_DUNGEON_WALL_PULSE, test_wall_pulse_calc},
    {TEST_CASE_DUNGEON_WALL_INVALID, test_wall_invalid_args}
};

static const TestSuiteDesc k_dungeon_wall_suite = {
    TEST_DUNGEON_WALL_SUITE_NAME,
    k_dungeon_wall_cases,
    sizeof(k_dungeon_wall_cases) / sizeof(k_dungeon_wall_cases[0])
};

void test_dungeon_wall_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_dungeon_wall_suite);
}
