#include "game/test_fps_monster_scaling.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_monster_scaling.h"
#include "game/test_fps_monster_scaling_defs.h"

static void test_health(TestCaseContext *ctx)
{
    TEST_CHECK_U32_EQ(ctx, fps_monster_scaling_scale_health(100U, 0U), 100U);
    TEST_CHECK_U32_EQ(ctx, fps_monster_scaling_scale_health(100U, 2U), 130U);
    TEST_CHECK_U32_EQ(ctx, fps_monster_scaling_scale_health(100U, 20U), 250U);
}

static void test_damage(TestCaseContext *ctx)
{
    TEST_CHECK_U32_EQ(ctx, fps_monster_scaling_scale_damage(50U, 0U), 50U);
    TEST_CHECK_U32_EQ(ctx, fps_monster_scaling_scale_damage(50U, 3U), 65U);
    TEST_CHECK_U32_EQ(ctx, fps_monster_scaling_scale_damage(50U, 15U), 100U);
}

static void test_speed(TestCaseContext *ctx)
{
    float s0 = fps_monster_scaling_scale_speed(4.0f, 0U);
    TEST_CHECK_FLOAT_NEAR(ctx, s0, 4.0f, 0.01f);
    float s2 = fps_monster_scaling_scale_speed(4.0f, 2U);
    TEST_CHECK_FLOAT_NEAR(ctx, s2, 4.4f, 0.01f);
}

void test_fps_monster_scaling_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_MONSTER_SCALING_CASE_HEALTH, test_health},
        {TEST_FPS_MONSTER_SCALING_CASE_DAMAGE, test_damage},
        {TEST_FPS_MONSTER_SCALING_CASE_SPEED, test_speed}
    };
    TestSuiteDesc suite = {TEST_FPS_MONSTER_SCALING_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
