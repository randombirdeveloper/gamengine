#include "game/test_fps_game_interpolation.h"
#include "fixtures/fixture_fps_game.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_game_interpolation.h"
#include "game/test_fps_game_interpolation_defs.h"
#include "math/math_defs.h"

static void test_interpolation(TestCaseContext *context)
{
    FpsGame *source = NULL;
    FpsRenderSnapshot snapshot = {0};
    FpsRenderSnapshot *current = &snapshot;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &source));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, current));
    FpsRenderSnapshot previous = *current;
    FpsRenderSnapshot rendered = {0};
    previous.player.yaw_degrees = TEST_FPS_INTERPOLATION_PREVIOUS_YAW;
    current->player.yaw_degrees = TEST_FPS_INTERPOLATION_CURRENT_YAW;
    current->player.position.x += FPS_F32_TWO;
    TEST_CHECK_OK(context, fps_game_interpolate_state(&previous, current, FPS_F32_HALF, &rendered));
    TEST_CHECK_FLOAT_NEAR(context, rendered.player.position.x, previous.player.position.x + FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, rendered.player.yaw_degrees, TEST_FPS_INTERPOLATION_MIDDLE_YAW, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, current->player.yaw_degrees, TEST_FPS_INTERPOLATION_CURRENT_YAW, MATH_EPSILON_F32);
    current->is_paused = true;
    TEST_CHECK_OK(context, fps_game_interpolate_state(&previous, current, FPS_F32_ZERO, &rendered));
    TEST_CHECK_FLOAT_NEAR(context, rendered.player.position.x, current->player.position.x, MATH_EPSILON_F32);
    TEST_CHECK_RESULT(context, fps_game_interpolate_state(&previous, current, NAN, &rendered), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_interpolate_state(&previous, current, FPS_F32_HALF, current), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_interpolate_state(NULL, current, FPS_F32_HALF, &rendered), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(source));
}

static void test_death_clock(TestCaseContext *context)
{
    FpsRenderSnapshot previous = {0};
    previous.monster_count = U32_ONE;
    previous.monsters[U32_ZERO].generation = U32_ONE;
    previous.monsters[U32_ZERO].animation.anim_state = FPS_MONSTER_ANIM_STATE_DEATH;
    FpsRenderSnapshot current = previous;
    current.monsters[U32_ZERO].animation.anim_time = FPS_F32_ONE;
    FpsRenderSnapshot rendered = {0};
    TEST_CHECK_OK(context, fps_game_interpolate_state(&previous, &current, FPS_F32_HALF, &rendered));
    TEST_CHECK_FLOAT_NEAR(context, rendered.monsters[U32_ZERO].animation.anim_time, FPS_F32_HALF, MATH_EPSILON_F32);
    current.monsters[U32_ZERO].generation += U32_ONE;
    TEST_CHECK_OK(context, fps_game_interpolate_state(&previous, &current, FPS_F32_HALF, &rendered));
    TEST_CHECK_FLOAT_NEAR(context, rendered.monsters[U32_ZERO].animation.anim_time, FPS_F32_ONE, MATH_EPSILON_F32);
    current.monsters[U32_ZERO].generation = previous.monsters[U32_ZERO].generation;
    current.monsters[U32_ZERO].is_active = true;
    TEST_CHECK_OK(context, fps_game_interpolate_state(&previous, &current, FPS_F32_HALF, &rendered));
    TEST_CHECK_FLOAT_NEAR(context, rendered.monsters[U32_ZERO].animation.anim_time, FPS_F32_ONE, MATH_EPSILON_F32);
}
void test_fps_game_interpolation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_INTERPOLATION_CASE, test_interpolation}, {TEST_FPS_INTERPOLATION_DEATH, test_death_clock}};
    TestSuiteDesc suite = {TEST_FPS_INTERPOLATION_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
