#include "game/test_fps_save_slot_state.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_save_slot_state.h"
#include "game/fps_scene_bindings.h"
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
    payload.version = FPS_SAVE_VERSION;
    game->energy.current = TEST_SAVE_STATE_ENERGY;
    game->hospital.prop_instance_count = U32_ONE;
    game->hospital.prop_instances[U32_ZERO].model_kind = FPS_HOSPITAL_PROP_GURNEY;
    game->hospital.prop_instances[U32_ZERO].role_id = FPS_INTERACTABLE_ROLE_GURNEY;
    game->hospital.prop_instances[U32_ZERO].position.x = TEST_SAVE_STATE_GURNEY_X;
    TEST_CHECK_OK(context, fps_save_slot_state_capture(game, &payload));
    TEST_CHECK_U32_EQ(context, payload.build_walls.active_count, U32_ONE);
    TEST_CHECK_OK(context, fps_save_slot_state_restore(game, &payload));
    TEST_CHECK_U32_EQ(context, game->build_walls.walls[U32_ZERO].health, FPS_BUILD_WALL_MAX_HEALTH - TEST_TACTICAL_DAMAGE);
    TEST_CHECK_FLOAT_NEAR(context, game->build_walls.walls[U32_ZERO].impact_seconds, FPS_F32_ZERO, TEST_TACTICAL_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, game->build_walls.fragment_seconds, TEST_TACTICAL_LIFETIME, TEST_TACTICAL_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, game->build_walls.placement_distance, TEST_TACTICAL_DISTANCE, TEST_TACTICAL_EPSILON);
    game->energy.current = FPS_F32_ZERO;
    game->hospital.prop_instances[U32_ZERO].position.x = FPS_F32_ZERO;
    TEST_CHECK_OK(context, fps_save_slot_state_restore(game, &payload));
    TEST_CHECK_FLOAT_NEAR(context, game->energy.current, TEST_SAVE_STATE_ENERGY, TEST_SAVE_STATE_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, game->hospital.prop_instances[U32_ZERO].position.x, TEST_SAVE_STATE_GURNEY_X, TEST_SAVE_STATE_EPSILON);
    TEST_CHECK_RESULT(context, fps_save_slot_state_capture(NULL, &payload), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_save_slot_state_restore(game, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    payload.build_walls.active_count = FPS_BUILD_WALL_CAPACITY + U32_ONE;
    TEST_CHECK_RESULT(context, fps_save_slot_state_restore(game, &payload), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_restore_preserves_cash_and_throwables(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsSaveSlotPayload payload = {0};
    payload.meta.player_cash = TEST_SAVE_STATE_SAVED_CASH;
    payload.meta.player_hp = (int32_t)TEST_SAVE_STATE_SAVED_HP;
    payload.throwable_inventory[FPS_THROWABLE_KIND_GRENADE] = TEST_SAVE_STATE_SAVED_BOMBS;

    game->tick = U64_ZERO;
    game->elapsed_seconds = FPS_F32_ZERO;
    TEST_CHECK_OK(context, fps_save_slot_state_restore(game, &payload));
    TEST_CHECK_U32_EQ(context, game->player.cash, TEST_SAVE_STATE_SAVED_CASH);
    TEST_CHECK_U32_EQ(context, game->throwables.inventory[FPS_THROWABLE_KIND_GRENADE], TEST_SAVE_STATE_SAVED_BOMBS);
    TEST_CHECK_U32_EQ(context, game->player.health, TEST_SAVE_STATE_SAVED_HP);

    game->tick = U64_ONE;
    game->elapsed_seconds = FPS_F32_ONE;
    game->player.cash = TEST_SAVE_STATE_SPENT_CASH;
    game->throwables.inventory[FPS_THROWABLE_KIND_GRENADE] = TEST_SAVE_STATE_REMAINING_BOMBS;
    TEST_CHECK_OK(context, fps_save_slot_state_restore(game, &payload));
    TEST_CHECK_U32_EQ(context, game->player.cash, TEST_SAVE_STATE_SPENT_CASH);
    TEST_CHECK_U32_EQ(context, game->throwables.inventory[FPS_THROWABLE_KIND_GRENADE], TEST_SAVE_STATE_REMAINING_BOMBS);
    TEST_CHECK_U32_EQ(context, game->player.health, TEST_SAVE_STATE_SAVED_HP);

    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_save_slot_state_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_SAVE_STATE_CASE, test_layout},
        {TEST_SAVE_STATE_CASE_PRESERVE, test_restore_preserves_cash_and_throwables}
    };
    const TestSuiteDesc suite = {TEST_SAVE_STATE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
