#include "game/test_dungeon_bow.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/dungeon_bow.h"
#include "game/test_dungeon_bow_defs.h"

static void test_bow_fire_and_update(TestCaseContext *ctx)
{
    DungeonBow bow;
    TEST_CHECK_OK(ctx, dungeon_bow_init(&bow));
    TEST_CHECK_TRUE(ctx, dungeon_bow_can_fire(&bow));
    TEST_CHECK_U32_EQ(ctx, bow.current_ammo, DUNGEON_BOW_DEFAULT_ARROWS);
    TEST_CHECK_U32_EQ(ctx, bow.active_arrow_count, DUNGEON_BOW_ZERO_U32);

    TEST_CHECK_OK(ctx, dungeon_bow_fire(&bow, TEST_BOW_ORIGIN_X, TEST_BOW_ORIGIN_Y, TEST_BOW_DIR_X, TEST_BOW_DIR_Y, true));
    TEST_CHECK_U32_EQ(ctx, bow.active_arrow_count, 1U);
    TEST_CHECK_U32_EQ(ctx, bow.current_ammo, DUNGEON_BOW_DEFAULT_ARROWS - 1U);
    TEST_CHECK_FALSE(ctx, dungeon_bow_can_fire(&bow));

    TEST_CHECK_OK(ctx, dungeon_bow_update(&bow, TEST_BOW_DT_TICK));
    TEST_CHECK_TRUE(ctx, bow.arrows[0].pos_x > TEST_BOW_ORIGIN_X);

    TEST_CHECK_OK(ctx, dungeon_bow_update(&bow, TEST_BOW_DT_LONG));
    TEST_CHECK_U32_EQ(ctx, bow.active_arrow_count, 0U);
    TEST_CHECK_TRUE(ctx, dungeon_bow_can_fire(&bow));
}

static void test_bow_ammo(TestCaseContext *ctx)
{
    DungeonBow bow;
    TEST_CHECK_OK(ctx, dungeon_bow_init(&bow));
    TEST_CHECK_OK(ctx, dungeon_bow_add_ammo(&bow, 10U));
    TEST_CHECK_U32_EQ(ctx, bow.current_ammo, DUNGEON_BOW_DEFAULT_ARROWS + 10U);

    TEST_CHECK_OK(ctx, dungeon_bow_add_ammo(&bow, 500U));
    TEST_CHECK_U32_EQ(ctx, bow.current_ammo, DUNGEON_BOW_MAX_ARROWS);
}

static void test_bow_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, dungeon_bow_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, dungeon_bow_can_fire(NULL));
    TEST_CHECK_RESULT(ctx, dungeon_bow_fire(NULL, 0.0f, 0.0f, 1.0f, 0.0f, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_bow_update(NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_bow_add_ammo(NULL, 5U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    DungeonBow bow;
    TEST_CHECK_OK(ctx, dungeon_bow_init(&bow));
    TEST_CHECK_RESULT(ctx, dungeon_bow_fire(&bow, 0.0f, 0.0f, 0.0f, 0.0f, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_bow_update(&bow, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_bow_cases[] = {
    {TEST_CASE_DUNGEON_BOW_FIRE_UPDATE, test_bow_fire_and_update},
    {TEST_CASE_DUNGEON_BOW_AMMO, test_bow_ammo},
    {TEST_CASE_DUNGEON_BOW_INVALID, test_bow_invalid_args}};

void test_dungeon_bow_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_BOW_SUITE_NAME;
    suite.cases = k_dungeon_bow_cases;
    suite.case_count = sizeof(k_dungeon_bow_cases) / sizeof(k_dungeon_bow_cases[0]);
    test_runner_register_suite(runner, &suite);
}
