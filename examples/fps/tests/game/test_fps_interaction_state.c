#include "game/test_fps_interaction_state.h"
#include "game/test_fps_interaction_state_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_interaction_state.h"
#include "game/fps_monster_defs.h"
#include "game/fps_scene_bindings.h"

static void test_fps_interaction_state_arbiter_priorities(TestCaseContext *context)
{
    FpsInteractionState state = {0};
    TEST_CHECK_OK(context, fps_interaction_state_init(&state, NULL));
    FpsWeaponInventory weapons = {0};

    TEST_CHECK_U32_EQ(context, state.active_hand_action, (uint32_t)FPS_HAND_ACTION_NONE);
    TEST_CHECK_TRUE(context, fps_action_arbiter_can_start(&state, &weapons, FPS_HAND_ACTION_INTERACT));

    bool granted = false;
    TEST_CHECK_OK(context, fps_action_arbiter_acquire(&state, &weapons, FPS_HAND_ACTION_INTERACT, TEST_FPS_ISTATE_DURATION, &granted));
    TEST_CHECK_TRUE(context, granted);
    TEST_CHECK_U32_EQ(context, state.active_hand_action, (uint32_t)FPS_HAND_ACTION_INTERACT);

    TEST_CHECK_FALSE(context, fps_action_arbiter_can_start(&state, &weapons, FPS_HAND_ACTION_MELEE));
    TEST_CHECK_FALSE(context, fps_action_arbiter_can_start(&state, &weapons, FPS_HAND_ACTION_RELOAD));
    TEST_CHECK_FALSE(context, fps_action_arbiter_can_start(&state, &weapons, FPS_HAND_ACTION_INTERACT));

    fps_action_arbiter_cancel_all(&state, &weapons, true);
    TEST_CHECK_U32_EQ(context, state.active_hand_action, (uint32_t)FPS_HAND_ACTION_NONE);

    weapons.melee.phase = FPS_MELEE_PHASE_WINDUP;
    TEST_CHECK_FALSE(context, fps_action_arbiter_can_start(&state, &weapons, FPS_HAND_ACTION_INTERACT));
    weapons.melee.phase = FPS_MELEE_PHASE_IDLE;
    TEST_CHECK_TRUE(context, fps_action_arbiter_can_start(&state, &weapons, FPS_HAND_ACTION_INTERACT));
}

static void test_fps_interaction_state_rising_edge_and_targets(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_ISTATE_PLAYER_Z);
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;

    TEST_CHECK_FALSE(context, game->hospital.doors[FPS_U32_ZERO].is_open);
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_ISTATE_DT, NULL));
    TEST_CHECK_FALSE(context, game->hospital.doors[FPS_U32_ZERO].is_open);

    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_ISTATE_DT_COMPLETE, NULL));
    TEST_CHECK_TRUE(context, game->hospital.doors[FPS_U32_ZERO].is_open);

    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, false, TEST_FPS_ISTATE_DT, NULL));
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_ISTATE_DT_COMPLETE, NULL));
    TEST_CHECK_FALSE(context, game->hospital.doors[FPS_U32_ZERO].is_open);
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, false, TEST_FPS_ISTATE_DT_COMPLETE, NULL));

    game->hospital.doors[FPS_U32_ZERO].is_despawned = true;
    game->hospital.prop_instance_count = FPS_U32_ONE;
    FpsHospitalPropInstance gurney = {0};
    gurney.room_index = FPS_U32_ZERO;
    gurney.model_kind = FPS_HOSPITAL_PROP_GURNEY;
    gurney.role_id = FPS_INTERACTABLE_ROLE_GURNEY;
    gurney.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_ISTATE_PROP_Z);
    gurney.scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    gurney.dimensions = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    gurney.generation = FPS_U32_ONE;
    game->hospital.prop_instances[FPS_U32_ZERO] = gurney;

    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_ISTATE_DT_COMPLETE, NULL));
    TEST_CHECK_TRUE(context, game->interaction.is_lying_on_gurney);
    TEST_CHECK_TRUE(context, game->hospital.prop_instances[FPS_U32_ZERO].is_occupied);

    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, false, TEST_FPS_ISTATE_DT_COMPLETE, NULL));
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_ISTATE_DT_COMPLETE, NULL));
    TEST_CHECK_FALSE(context, game->interaction.is_lying_on_gurney);
    TEST_CHECK_FALSE(context, game->hospital.prop_instances[FPS_U32_ZERO].is_occupied);
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, false, TEST_FPS_ISTATE_DT_COMPLETE, NULL));

    game->hospital.prop_instance_count = FPS_U32_ZERO;
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_ISTATE_PLAYER_Z);
    game->monster_count = FPS_U32_ONE;
    game->monsters[FPS_U32_ZERO] = (FpsMonster){0};
    game->monsters[FPS_U32_ZERO].is_active = true;
    game->monsters[FPS_U32_ZERO].role = FPS_MONSTER_ROLE_TRAINING;
    game->monsters[FPS_U32_ZERO].generation = FPS_U32_ONE;
    game->monsters[FPS_U32_ZERO].health = TEST_FPS_ISTATE_DAMAGED_HP;
    game->monsters[FPS_U32_ZERO].max_health = TEST_FPS_ISTATE_MAX_HP;
    game->monsters[FPS_U32_ZERO].position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_ISTATE_MONSTER_Z);

    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, TEST_FPS_ISTATE_DT_COMPLETE, NULL));
    TEST_CHECK_U32_EQ(context, game->monsters[FPS_U32_ZERO].health, TEST_FPS_ISTATE_MAX_HP);

    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_fps_interaction_state_invalid_args(TestCaseContext *context)
{
    FpsInteractionState state = {0};
    FpsWeaponInventory weapons = {0};
    bool granted = false;

    TEST_CHECK_RESULT(context, fps_interaction_state_init(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_state_step(NULL, NULL, false, TEST_FPS_ISTATE_DT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_state_step(&state, NULL, false, TEST_FPS_ISTATE_DT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(context, fps_action_arbiter_can_start(NULL, &weapons, FPS_HAND_ACTION_INTERACT));
    TEST_CHECK_FALSE(context, fps_action_arbiter_can_start(&state, NULL, FPS_HAND_ACTION_INTERACT));
    TEST_CHECK_RESULT(context, fps_action_arbiter_acquire(NULL, &weapons, FPS_HAND_ACTION_INTERACT, TEST_FPS_ISTATE_DURATION, &granted), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_action_arbiter_acquire(&state, NULL, FPS_HAND_ACTION_INTERACT, TEST_FPS_ISTATE_DURATION, &granted), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_action_arbiter_acquire(&state, &weapons, FPS_HAND_ACTION_INTERACT, TEST_FPS_ISTATE_DURATION, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_interaction_state_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_ISTATE_CASE_ARBITER_PRIORITIES, test_fps_interaction_state_arbiter_priorities},
        {TEST_FPS_ISTATE_CASE_RISING_EDGE_AND_TARGETS, test_fps_interaction_state_rising_edge_and_targets},
        {TEST_FPS_ISTATE_CASE_INVALID_ARGS, test_fps_interaction_state_invalid_args}
    };
    TestSuiteDesc suite = {TEST_FPS_ISTATE_SUITE_NAME, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
