#include "game/test_fps_save_slot_state.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_save_slot_state.h"
#include "game/test_fps_save_slot_state_defs.h"
#include "game/test_fps_tactical_defs.h"

static void test_layout(TestCaseContext *context)
{
    TEST_CHECK_TRUE(context, sizeof(FpsSavedBuildWall) == TEST_SAVE_WALL_BYTES);
    TEST_CHECK_TRUE(context, sizeof(FpsSavedBuildWalls) == TEST_SAVE_WALLS_BYTES);
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->build_walls.fragment_seconds = TEST_TACTICAL_LIFETIME;
    game->build_walls.placement_distance = TEST_TACTICAL_DISTANCE;
    TEST_CHECK_OK(context, fps_build_wall_spawn(&game->build_walls, vec3_zero(), FPS_F32_ZERO, NULL));
    TEST_CHECK_OK(context, fps_build_wall_apply_damage(&game->build_walls, U32_ZERO, TEST_TACTICAL_DAMAGE, NULL));
    FpsSaveSlotPayload payload = {0};
    TEST_CHECK_OK(context, fps_save_slot_state_capture(game, &payload));
    TEST_CHECK_U32_EQ(context, payload.build_walls.active_count, U32_ONE);
    TEST_CHECK_OK(context, fps_save_slot_state_restore(game, &payload));
    TEST_CHECK_U32_EQ(context, game->build_walls.walls[U32_ZERO].health, FPS_BUILD_WALL_MAX_HEALTH - TEST_TACTICAL_DAMAGE);
    TEST_CHECK_FLOAT_NEAR(context, game->build_walls.walls[U32_ZERO].impact_seconds, FPS_F32_ZERO, TEST_TACTICAL_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, game->build_walls.fragment_seconds, TEST_TACTICAL_LIFETIME, TEST_TACTICAL_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, game->build_walls.placement_distance, TEST_TACTICAL_DISTANCE, TEST_TACTICAL_EPSILON);
    TEST_CHECK_RESULT(context, fps_save_slot_state_capture(NULL, &payload), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_save_slot_state_restore(game, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    payload.build_walls.active_count = FPS_BUILD_WALL_CAPACITY + U32_ONE;
    TEST_CHECK_RESULT(context, fps_save_slot_state_restore(game, &payload), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_save_slot_state_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_SAVE_STATE_CASE, test_layout}};
    const TestSuiteDesc suite = {TEST_SAVE_STATE_SUITE, cases, U32_ONE};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
