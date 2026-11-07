#include "game/test_fps_interaction_actions.h"
#include "core/core_defs.h"
#include "game/fps_surface_query_defs.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_interaction_actions_defs.h"
#include "game/fps_interaction_actions.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"

static void test_light_actions(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->monster_count = U32_ZERO;
    Vec3 position = game->room_lights.switch_positions[INDEX_FIRST];
    game->player.position = position;
    game->player.position.y = FPS_F32_ZERO;
    game->player.position.z -= FPS_F32_ONE;
    game->player.current_eye_height = position.y;
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    FpsInteractionState *state = &game->interaction;
    FpsInteractionFocus direct = {0};
    TEST_CHECK_OK(context, fps_room_light_evaluate_focus(&game->room_lights, &state->config, &game->player, &direct));
    TEST_CHECK_TRUE(context, direct.has_focus);
    FpsSurfaceHit obstruction = {0};
    Vec3 eye = game->player.position;
    eye.y += game->player.current_eye_height;
    TEST_CHECK_OK(context, fps_surface_query_ray(&game->hospital,
        ray3_create(eye, vec3_sub(position, eye)), direct.distance, &obstruction));
    TEST_CHECK_TRUE(context, !obstruction.hit || obstruction.distance >= direct.distance - FPS_ROOM_LIGHT_EPSILON);
    TEST_CHECK_OK(context, fps_interaction_state_step(state, game, false, FPS_F32_ZERO, NULL));
    TEST_CHECK_U32_EQ(context, state->current_focus.target_kind, FPS_FOCUS_TARGET_LIGHT_SWITCH);
    TEST_CHECK_OK(context, fps_interaction_state_step(state, game, true, FPS_F32_ZERO, NULL));
    TEST_CHECK_FALSE(context, game->room_lights.is_lit[INDEX_FIRST]);
    TEST_CHECK_OK(context, fps_interaction_state_step(state, game, true, FPS_F32_ZERO, NULL));
    TEST_CHECK_FALSE(context, game->room_lights.is_lit[INDEX_FIRST]);
    TEST_CHECK_OK(context, fps_interaction_state_step(state, game, false, FPS_F32_ONE, NULL));
    TEST_CHECK_OK(context, fps_interaction_state_step(state, game, true, FPS_F32_ZERO, NULL));
    TEST_CHECK_TRUE(context, game->room_lights.is_lit[INDEX_FIRST]);
    FpsInteractionFocus focus = {0};
    TEST_CHECK_RESULT(context, fps_interaction_actions_execute(NULL, game, &focus, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_actions_evaluate(NULL, game, FPS_F32_ZERO, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    game->player.position.z = position.z + FPS_F32_ONE;
    game->player.yaw_degrees = FPS_HALF_TURN_DEG;
    state->current_focus.has_focus = false;
    TEST_CHECK_OK(context, fps_interaction_actions_evaluate(state, game, FPS_F32_ZERO, &focus));
    TEST_CHECK_TRUE(context, !focus.has_focus || focus.target_kind != FPS_FOCUS_TARGET_LIGHT_SWITCH);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_interaction_actions_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_ACTIONS_CASE, test_light_actions}};
    static const TestSuiteDesc suite = {TEST_FPS_ACTIONS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
