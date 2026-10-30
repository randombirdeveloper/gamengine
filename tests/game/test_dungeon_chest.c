#include "game/test_dungeon_chest.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/dungeon_chest.h"
#include "game/test_dungeon_chest_defs.h"

static void test_chest_lifecycle(TestCaseContext *ctx)
{
    DungeonChest chest;
    TEST_CHECK_OK(ctx, dungeon_chest_init(&chest, TEST_CHEST_POS_X, TEST_CHEST_POS_Y, DUNGEON_CHEST_TYPE_GOLDEN, false));
    TEST_CHECK_I64_EQ(ctx, (int64_t)chest.tile_x, (int64_t)TEST_CHEST_POS_X);
    TEST_CHECK_I64_EQ(ctx, (int64_t)chest.tile_y, (int64_t)TEST_CHEST_POS_Y);
    TEST_CHECK_I64_EQ(ctx, (int64_t)chest.state, (int64_t)DUNGEON_CHEST_STATE_CLOSED);
    TEST_CHECK_U32_EQ(ctx, chest.gold_reward, DUNGEON_CHEST_GOLD_GOLDEN);

    uint32_t gold = 0U;
    uint32_t item = 0U;
    TEST_CHECK_OK(ctx, dungeon_chest_open(&chest, false, &gold, &item));
    TEST_CHECK_I64_EQ(ctx, (int64_t)chest.state, (int64_t)DUNGEON_CHEST_STATE_OPENED);
    TEST_CHECK_U32_EQ(ctx, gold, DUNGEON_CHEST_GOLD_GOLDEN);

    uint32_t gold_again = 0U;
    TEST_CHECK_OK(ctx, dungeon_chest_open(&chest, false, &gold_again, &item));
    TEST_CHECK_U32_EQ(ctx, gold_again, DUNGEON_CHEST_ZERO_U32);

    DungeonChest locked;
    TEST_CHECK_OK(ctx, dungeon_chest_init(&locked, TEST_CHEST_OTHER_X, TEST_CHEST_OTHER_Y, DUNGEON_CHEST_TYPE_MYSTIC, true));
    TEST_CHECK_I64_EQ(ctx, (int64_t)locked.state, (int64_t)DUNGEON_CHEST_STATE_LOCKED);
    TEST_CHECK_RESULT(ctx, dungeon_chest_open(&locked, false, &gold, &item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, dungeon_chest_open(&locked, true, &gold, &item));
    TEST_CHECK_U32_EQ(ctx, gold, DUNGEON_CHEST_GOLD_MYSTIC);
}

static void test_chest_system(TestCaseContext *ctx)
{
    DungeonChestSystem sys;
    TEST_CHECK_OK(ctx, dungeon_chest_system_init(&sys));
    TEST_CHECK_U32_EQ(ctx, sys.count, DUNGEON_CHEST_ZERO_U32);

    DungeonChest c1;
    TEST_CHECK_OK(ctx, dungeon_chest_init(&c1, TEST_CHEST_POS_X, TEST_CHEST_POS_Y, DUNGEON_CHEST_TYPE_WOODEN, false));
    TEST_CHECK_OK(ctx, dungeon_chest_system_add(&sys, &c1));
    TEST_CHECK_U32_EQ(ctx, sys.count, DUNGEON_CHEST_ONE_U32);

    DungeonChest *found = dungeon_chest_system_find_at(&sys, TEST_CHEST_POS_X, TEST_CHEST_POS_Y);
    TEST_CHECK_NOT_NULL(ctx, found);
    TEST_CHECK_NULL(ctx, dungeon_chest_system_find_at(&sys, 99, 99));

    uint32_t gold = 0U;
    uint32_t item = 0U;
    TEST_CHECK_OK(ctx, dungeon_chest_system_open_at(&sys, TEST_CHEST_POS_X, TEST_CHEST_POS_Y, false, &gold, &item));
    TEST_CHECK_U32_EQ(ctx, gold, DUNGEON_CHEST_GOLD_WOODEN);
    TEST_CHECK_U32_EQ(ctx, sys.total_opened, DUNGEON_CHEST_ONE_U32);
}

static void test_chest_invalid_args(TestCaseContext *ctx)
{
    uint32_t gold = 0U;
    uint32_t item = 0U;
    TEST_CHECK_RESULT(ctx, dungeon_chest_init(NULL, 0, 0, 0, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_chest_open(NULL, false, &gold, &item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_chest_system_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_chest_system_add(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, dungeon_chest_system_find_at(NULL, 0, 0));
    TEST_CHECK_RESULT(ctx, dungeon_chest_system_open_at(NULL, 0, 0, false, &gold, &item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_chest_cases[] = {
    {TEST_CASE_DUNGEON_CHEST_LIFECYCLE, test_chest_lifecycle},
    {TEST_CASE_DUNGEON_CHEST_SYSTEM, test_chest_system},
    {TEST_CASE_DUNGEON_CHEST_INVALID, test_chest_invalid_args}};

void test_dungeon_chest_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_CHEST_SUITE_NAME;
    suite.cases = k_dungeon_chest_cases;
    suite.case_count = sizeof(k_dungeon_chest_cases) / sizeof(k_dungeon_chest_cases[0]);
    test_runner_register_suite(runner, &suite);
}
