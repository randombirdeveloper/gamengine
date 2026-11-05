#include "game/test_dungeon_loot.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/dungeon_loot.h"
#include "game/test_dungeon_loot_defs.h"

static void test_loot_spawn_and_collect(TestCaseContext *ctx)
{
    DungeonLootSystem sys;
    TEST_CHECK_OK(ctx, dungeon_loot_system_init(&sys));
    TEST_CHECK_U32_EQ(ctx, sys.active_count, DUNGEON_LOOT_ZERO_U32);

    TEST_CHECK_OK(ctx, dungeon_loot_system_spawn(&sys, TEST_LOOT_SPAWN_X, TEST_LOOT_SPAWN_Y, DUNGEON_LOOT_TYPE_GOLD, TEST_LOOT_GOLD_AMOUNT));
    TEST_CHECK_OK(ctx, dungeon_loot_system_spawn(&sys, TEST_LOOT_SPAWN_X + 10.0f, TEST_LOOT_SPAWN_Y + 10.0f, DUNGEON_LOOT_TYPE_HEALTH_POTION, TEST_LOOT_POTION_AMOUNT));
    TEST_CHECK_U32_EQ(ctx, sys.active_count, 2U);

    uint32_t gold = 0U;
    uint32_t potions = 0U;
    uint32_t arrows = 0U;
    TEST_CHECK_OK(ctx, dungeon_loot_system_collect_near(&sys, TEST_LOOT_SPAWN_X, TEST_LOOT_SPAWN_Y, DUNGEON_LOOT_PICKUP_RADIUS, &gold, &potions, &arrows));
    TEST_CHECK_U32_EQ(ctx, gold, TEST_LOOT_GOLD_AMOUNT);
    TEST_CHECK_U32_EQ(ctx, potions, TEST_LOOT_POTION_AMOUNT);
    TEST_CHECK_U32_EQ(ctx, arrows, 0U);
    TEST_CHECK_U32_EQ(ctx, sys.active_count, DUNGEON_LOOT_ZERO_U32);
    TEST_CHECK_U32_EQ(ctx, sys.total_collected_gold, TEST_LOOT_GOLD_AMOUNT);
}

static void test_loot_update_expiry(TestCaseContext *ctx)
{
    DungeonLootSystem sys;
    TEST_CHECK_OK(ctx, dungeon_loot_system_init(&sys));
    TEST_CHECK_OK(ctx, dungeon_loot_system_spawn(&sys, TEST_LOOT_SPAWN_X, TEST_LOOT_SPAWN_Y, DUNGEON_LOOT_TYPE_GOLD, TEST_LOOT_GOLD_AMOUNT));
    TEST_CHECK_U32_EQ(ctx, sys.active_count, 1U);

    TEST_CHECK_OK(ctx, dungeon_loot_system_update(&sys, TEST_LOOT_DT_SMALL));
    TEST_CHECK_U32_EQ(ctx, sys.active_count, 1U);

    TEST_CHECK_OK(ctx, dungeon_loot_system_update(&sys, TEST_LOOT_DT_LARGE));
    TEST_CHECK_U32_EQ(ctx, sys.active_count, 0U);
}

static void test_loot_invalid_args(TestCaseContext *ctx)
{
    uint32_t gold = 0U;
    uint32_t potions = 0U;
    uint32_t arrows = 0U;
    TEST_CHECK_RESULT(ctx, dungeon_loot_system_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_loot_system_spawn(NULL, 0.0f, 0.0f, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_loot_system_update(NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_loot_system_collect_near(NULL, 0.0f, 0.0f, 0.0f, &gold, &potions, &arrows), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    DungeonLootSystem sys;
    TEST_CHECK_OK(ctx, dungeon_loot_system_init(&sys));
    TEST_CHECK_RESULT(ctx, dungeon_loot_system_spawn(&sys, 0.0f, 0.0f, 99U, 10U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_loot_system_update(&sys, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_loot_system_collect_near(&sys, 0.0f, 0.0f, 10.0f, NULL, &potions, &arrows), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_loot_cases[] = {
    {TEST_CASE_DUNGEON_LOOT_SPAWN_COLLECT, test_loot_spawn_and_collect},
    {TEST_CASE_DUNGEON_LOOT_UPDATE_EXPIRY, test_loot_update_expiry},
    {TEST_CASE_DUNGEON_LOOT_INVALID, test_loot_invalid_args}};

void test_dungeon_loot_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_LOOT_SUITE_NAME;
    suite.cases = k_dungeon_loot_cases;
    suite.case_count = sizeof(k_dungeon_loot_cases) / sizeof(k_dungeon_loot_cases[0]);
    test_runner_register_suite(runner, &suite);
}
