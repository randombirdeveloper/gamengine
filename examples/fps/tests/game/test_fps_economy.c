#include "game/test_fps_economy.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_economy.h"
#include "game/test_fps_economy_defs.h"

static void test_rewards(TestCaseContext *ctx)
{
    uint32_t r_zombie = fps_economy_calculate_kill_reward(FPS_MONSTER_ZOMBIE, 120U, false, false);
    TEST_CHECK_U32_EQ(ctx, r_zombie, FPS_ECONOMY_REWARD_ZOMBIE + 12U);

    uint32_t r_headshot = fps_economy_calculate_kill_reward(FPS_MONSTER_ZOMBIE, 120U, true, false);
    TEST_CHECK_U32_EQ(ctx, r_headshot, r_zombie + FPS_ECONOMY_HEADSHOT_BONUS);

    uint32_t r_backstab = fps_economy_calculate_kill_reward(FPS_MONSTER_ZOMBIE, 120U, false, true);
    TEST_CHECK_U32_EQ(ctx, r_backstab, r_zombie + FPS_ECONOMY_BACKSTAB_BONUS);

    uint32_t r_tank = fps_economy_calculate_kill_reward(FPS_MONSTER_TANK, 450U, false, false);
    TEST_CHECK_U32_EQ(ctx, r_tank, FPS_ECONOMY_REWARD_TANK + 45U);
}

static void test_award_spend(TestCaseContext *ctx)
{
    uint32_t cash = FPS_ECONOMY_STARTING_CASH;
    TEST_CHECK_OK(ctx, fps_economy_award_cash(&cash, 150U));
    TEST_CHECK_U32_EQ(ctx, cash, 450U);

    TEST_CHECK_OK(ctx, fps_economy_spend_cash(&cash, 200U));
    TEST_CHECK_U32_EQ(ctx, cash, 250U);

    TEST_CHECK_RESULT(ctx, fps_economy_spend_cash(&cash, 300U), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_U32_EQ(ctx, cash, 250U);
}

static void test_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_economy_award_cash(NULL, 100U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_economy_spend_cash(NULL, 100U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_economy_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_ECONOMY_CASE_REWARDS, test_rewards},
        {TEST_FPS_ECONOMY_CASE_AWARD_SPEND, test_award_spend},
        {TEST_FPS_ECONOMY_CASE_GUARDS, test_guards}
    };
    TestSuiteDesc suite = {TEST_FPS_ECONOMY_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
