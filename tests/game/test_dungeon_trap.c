#include "game/test_dungeon_trap.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_trap.h"
#include "game/test_dungeon_trap_defs.h"

static void test_trap_lifecycle_and_trigger(TestCaseContext *ctx)
{
    DungeonTrapPool pool;
    TEST_CHECK_OK(ctx, dungeon_trap_pool_init(&pool));
    TEST_CHECK_U32_EQ(ctx, pool.trap_count, 0U);

    TEST_CHECK_OK(ctx, dungeon_trap_spawn(&pool, TEST_TRAP_POS_X, TEST_TRAP_POS_Y, TEST_TRAP_DAMAGE));
    TEST_CHECK_U32_EQ(ctx, pool.trap_count, 1U);
    TEST_CHECK_U32_EQ(ctx, pool.traps[0].state, DUNGEON_TRAP_STATE_ARMED);

    float damage_dealt = 0.0f;
    TEST_CHECK_OK(ctx, dungeon_trap_check_trigger(&pool, TEST_TRAP_POS_X, TEST_TRAP_POS_Y, &damage_dealt));
    TEST_CHECK_FLOAT_NEAR(ctx, damage_dealt, TEST_TRAP_DAMAGE, 0.001f);
    TEST_CHECK_U32_EQ(ctx, pool.traps[0].state, DUNGEON_TRAP_STATE_COOLDOWN);

    damage_dealt = 0.0f;
    TEST_CHECK_OK(ctx, dungeon_trap_check_trigger(&pool, TEST_TRAP_POS_X, TEST_TRAP_POS_Y, &damage_dealt));
    TEST_CHECK_FLOAT_NEAR(ctx, damage_dealt, 0.0f, 0.001f);

    TEST_CHECK_OK(ctx, dungeon_trap_update(&pool, TEST_TRAP_COOLDOWN_SEC));
    TEST_CHECK_U32_EQ(ctx, pool.traps[0].state, DUNGEON_TRAP_STATE_ARMED);
}

static void test_trap_capacity_and_render(TestCaseContext *ctx)
{
    DungeonTrapPool pool;
    TEST_CHECK_OK(ctx, dungeon_trap_pool_init(&pool));
    for (uint32_t i = 0U; i < DUNGEON_MAX_TRAPS; ++i) {
        TEST_CHECK_OK(ctx, dungeon_trap_spawn(&pool, 10.0f, 10.0f, 10.0f));
    }
    TEST_CHECK_RESULT(ctx, dungeon_trap_spawn(&pool, 10.0f, 10.0f, 10.0f), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    uint32_t pixels[TEST_TRAP_SCREEN_SIZE] = {0};
    TEST_CHECK_OK(ctx, dungeon_trap_render(&pool, pixels, TEST_TRAP_SCREEN_W, TEST_TRAP_SCREEN_H, 0.0f, 0.0f));
}

static void test_trap_invalid_args(TestCaseContext *ctx)
{
    float damage = 0.0f;
    uint32_t pixels[16] = {0};
    TEST_CHECK_RESULT(ctx, dungeon_trap_pool_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_trap_spawn(NULL, 0.0f, 0.0f, 10.0f), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(ctx, dungeon_trap_update(NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_trap_check_trigger(NULL, 0.0f, 0.0f, &damage), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_trap_render(NULL, pixels, 4U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    DungeonTrapPool pool;
    TEST_CHECK_OK(ctx, dungeon_trap_pool_init(&pool));
    TEST_CHECK_RESULT(ctx, dungeon_trap_update(&pool, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_trap_check_trigger(&pool, 0.0f, 0.0f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_trap_render(&pool, NULL, 4U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_trap_render(&pool, pixels, 0U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_trap_cases[] = {
    {TEST_CASE_DUNGEON_TRAP_TRIGGER, test_trap_lifecycle_and_trigger},
    {TEST_CASE_DUNGEON_TRAP_RENDER, test_trap_capacity_and_render},
    {TEST_CASE_DUNGEON_TRAP_INVALID, test_trap_invalid_args}};

void test_dungeon_trap_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_TRAP_SUITE_NAME;
    suite.cases = k_dungeon_trap_cases;
    suite.case_count = sizeof(k_dungeon_trap_cases) / sizeof(k_dungeon_trap_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
