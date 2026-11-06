#include "game/test_fps_shot_apply.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_game.h"
#include "game/fps_shot_apply.h"
#include "game/test_fps_shot_apply_defs.h"

static void test_shot_apply_invalid_args(TestCaseContext *ctx)
{
    FpsGame game = {0};
    FpsShotResult result = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_shot_apply_execute(NULL, &result, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_shot_apply_execute(&game, NULL, NULL)));
}

static void test_shot_apply_unaccepted_or_stale(TestCaseContext *ctx)
{
    FpsGame game = {0};
    game.last_applied_shot_id = U32_ONE;
    FpsShotResult result = {0};
    result.accepted = false;
    result.shot_id = U32_TWO;
    TEST_CHECK_OK(ctx, fps_shot_apply_execute(&game, &result, NULL));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)game.last_applied_shot_id, U32_ONE);

    result.accepted = true;
    result.shot_id = U32_ONE;
    TEST_CHECK_OK(ctx, fps_shot_apply_execute(&game, &result, NULL));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)game.last_applied_shot_id, U32_ONE);
}

void test_fps_shot_apply_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SHOT_APPLY_CASE_INVALID, test_shot_apply_invalid_args },
        { TEST_FPS_SHOT_APPLY_CASE_UNACCEPTED, test_shot_apply_unaccepted_or_stale }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SHOT_APPLY_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
