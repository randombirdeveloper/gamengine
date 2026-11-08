#include "game/test_fps_gurney_mobility.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_energy.h"
#include "game/fps_feedback_events.h"
#include "game/fps_game.h"
#include "game/fps_gurney_mobility_defs.h"
#include "game/fps_interaction_state.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_scene_bindings_defs.h"
#include "game/test_fps_gurney_mobility_defs.h"
#include "vfs/vfs_backend_os.h"

static FpsGurneyMobilityTuning mobility_tuning(void)
{
    return (FpsGurneyMobilityTuning){TEST_GURNEY_MOBILITY_HOLD, TEST_GURNEY_MOBILITY_PUSH,
        TEST_GURNEY_MOBILITY_PULL, TEST_GURNEY_MOBILITY_FAST, TEST_GURNEY_MOBILITY_TURN,
        TEST_GURNEY_MOBILITY_SHOVE, TEST_GURNEY_MOBILITY_DECEL, TEST_GURNEY_MOBILITY_WHEEL_SOUND,
        TEST_GURNEY_MOBILITY_IMPACT_SOUND, TEST_GURNEY_MOBILITY_SOUND_SECONDS,
        TEST_GURNEY_MOBILITY_HIDE_EYE, TEST_GURNEY_MOBILITY_GRAB_DISTANCE,
        TEST_GURNEY_MOBILITY_IMPACT_DISTANCE,
        {TEST_GURNEY_MOBILITY_BED_BOTTOM, TEST_GURNEY_MOBILITY_BED_THICKNESS,
            TEST_GURNEY_MOBILITY_CHASSIS_HEIGHT, TEST_GURNEY_MOBILITY_WHEEL_RADIUS,
            TEST_GURNEY_MOBILITY_HIDE_CLEARANCE}};
}

static FpsEnergyTuning energy_tuning(void)
{
    return (FpsEnergyTuning){TEST_GURNEY_MOBILITY_ENERGY_MAX, TEST_GURNEY_MOBILITY_PUSH,
        TEST_GURNEY_MOBILITY_PUSH, TEST_GURNEY_MOBILITY_PUSH, TEST_GURNEY_MOBILITY_FAST,
        TEST_GURNEY_MOBILITY_SHOVE, TEST_GURNEY_MOBILITY_PULL, TEST_GURNEY_MOBILITY_PUSH,
        TEST_GURNEY_MOBILITY_PULL, TEST_GURNEY_MOBILITY_FAST, TEST_GURNEY_MOBILITY_PULL,
        TEST_GURNEY_MOBILITY_ENERGY_LOW, TEST_GURNEY_MOBILITY_ENERGY_ENTER,
        TEST_GURNEY_MOBILITY_ENERGY_EXIT, TEST_GURNEY_MOBILITY_ENERGY_MIN_SPEED,
        TEST_GURNEY_MOBILITY_PUSH, TEST_GURNEY_MOBILITY_PULL};
}

static void setup_game(FpsGame *game)
{
    game->interaction_tuning.gurney_mobility = mobility_tuning();
    game->interaction_tuning.energy = energy_tuning();
    engine_result_ignore(fps_energy_init(&game->energy, &game->interaction_tuning.energy));
    game->hospital.prop_instance_count = FPS_U32_ONE;
    FpsHospitalPropInstance *prop = &game->hospital.prop_instances[FPS_U32_ZERO];
    *prop = (FpsHospitalPropInstance){0};
    prop->model_kind = FPS_HOSPITAL_PROP_GURNEY;
    prop->role_id = FPS_INTERACTABLE_ROLE_GURNEY;
    prop->generation = FPS_U32_ONE;
    prop->position = game->hospital.rooms[FPS_U32_ZERO].center;
    prop->scale = vec3_one();
    prop->dimensions = vec3_create(TEST_GURNEY_MOBILITY_DIMENSION,
        TEST_GURNEY_MOBILITY_DIMENSION, TEST_GURNEY_MOBILITY_DIMENSION);
    game->player.position = vec3_sub(prop->position,
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    game->interaction.current_focus = (FpsInteractionFocus){.has_focus = true,
        .target_kind = FPS_FOCUS_TARGET_GURNEY, .target_index = FPS_U32_ZERO,
        .target_generation = FPS_U32_ONE, .action_kind = FPS_INTERACT_ACTION_GURNEY_LIE,
        .is_available = true};
}

static EngineResult load_real_tuning(Allocator *allocator, FpsInteractionTuning *out_tuning)
{
    VfsContext vfs = {0};
    VfsBackendOs *backend = NULL;
    EngineResult status = vfs_context_create(allocator, &vfs);
    if (status == ENGINE_RESULT_OK) {
        status = vfs_backend_os_create(allocator,
            string_view_from_cstr(TEST_GURNEY_MOBILITY_CFG_PATH), true, &backend);
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_mount(&vfs, string_view_from_cstr(TEST_GURNEY_MOBILITY_CFG_MOUNT),
            I32_ZERO, vfs_backend_os_as_backend(backend), true);
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_interaction_tuning_load(allocator, &vfs, out_tuning);
    }
    engine_result_ignore(vfs_context_destroy(&vfs));
    return status;
}

static void test_flow(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    setup_game(game);
    FpsGameInput input = {.interact = true, .move_forward = FPS_F32_ONE};
    Vec3 before = game->hospital.prop_instances[FPS_U32_ZERO].position;
    TEST_CHECK_OK(context, fps_gurney_mobility_step(&game->gurney_mobility, game,
        &input, TEST_GURNEY_MOBILITY_DT, NULL));
    TEST_CHECK_U32_EQ(context, game->gurney_mobility.mode, FPS_GURNEY_MOBILITY_GRABBED);
    input = (FpsGameInput){.interact = true, .move_forward = FPS_F32_ONE};
    TEST_CHECK_OK(context, fps_gurney_mobility_step(&game->gurney_mobility, game,
        &input, TEST_GURNEY_MOBILITY_DT, NULL));
    TEST_CHECK_TRUE(context, vec3_distance(before,
        game->hospital.prop_instances[FPS_U32_ZERO].position) > TEST_GURNEY_MOBILITY_EPSILON);
    input = (FpsGameInput){.interact = true, .fire = true};
    TEST_CHECK_OK(context, fps_gurney_mobility_step(&game->gurney_mobility, game,
        &input, TEST_GURNEY_MOBILITY_DT, NULL));
    TEST_CHECK_U32_EQ(context, game->gurney_mobility.mode, FPS_GURNEY_MOBILITY_ROLLING);
    TEST_CHECK_OK(context, fps_gurney_mobility_init(&game->gurney_mobility));
    setup_game(game);
    game->player.stance = FPS_STANCE_CROUCH;
    input = (FpsGameInput){.interact = true};
    TEST_CHECK_OK(context, fps_gurney_mobility_step(&game->gurney_mobility, game,
        &input, TEST_GURNEY_MOBILITY_HOLD * FPS_F32_HALF, NULL));
    input = (FpsGameInput){0};
    TEST_CHECK_OK(context, fps_gurney_mobility_step(&game->gurney_mobility, game,
        &input, TEST_GURNEY_MOBILITY_HOLD * FPS_F32_HALF, NULL));
    TEST_CHECK_U32_EQ(context, game->gurney_mobility.mode, FPS_GURNEY_MOBILITY_HIDDEN);
    TEST_CHECK_FLOAT_NEAR(context, game->player.current_eye_height,
        TEST_GURNEY_MOBILITY_HIDE_EYE, TEST_GURNEY_MOBILITY_EPSILON);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_hold_through_game_update(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_OK(context, load_real_tuning(context->allocator, &game->interaction_tuning));
    game->has_interaction_tuning = true;
    TEST_CHECK_OK(context, fps_game_restart(game));
    setup_game(game);
    Vec3 before = game->hospital.prop_instances[FPS_U32_ZERO].position;
    Vec3 player_before = game->player.position;
    for (uint32_t tick = FPS_U32_ZERO; tick < TEST_GURNEY_MOBILITY_HOLD_TICKS; tick += FPS_U32_ONE) {
        FpsGameInput input = {.interact = true, .switch_slot = game->weapons.active_slot};
        TEST_CHECK_OK(context, fps_game_update(game, &input, TEST_GURNEY_MOBILITY_TICK_DT, NULL));
    }
    TEST_CHECK_U32_EQ(context, game->gurney_mobility.mode, FPS_GURNEY_MOBILITY_GRABBED);
    TEST_CHECK_TRUE(context, vec3_distance(before, game->hospital.prop_instances[FPS_U32_ZERO].position) > TEST_GURNEY_MOBILITY_EPSILON);
    TEST_CHECK_TRUE(context, vec3_distance(player_before, game->player.position) > TEST_GURNEY_MOBILITY_EPSILON);
    TEST_CHECK_OK(context, fps_game_restart(game));
    setup_game(game);
    game->player.stance = FPS_STANCE_CROUCH;
    for (uint32_t tick = FPS_U32_ZERO; tick < TEST_GURNEY_MOBILITY_HIDE_SETTLE_TICKS; tick += FPS_U32_ONE) {
        bool interact = (tick <= TEST_GURNEY_MOBILITY_HIDE_HOLD_TICKS);
        FpsGameInput input = {.interact = interact, .switch_slot = game->weapons.active_slot};
        TEST_CHECK_OK(context, fps_game_update(game, &input, TEST_GURNEY_MOBILITY_TICK_DT, NULL));
    }
    TEST_CHECK_U32_EQ(context, game->gurney_mobility.mode, FPS_GURNEY_MOBILITY_HIDDEN);
    TEST_CHECK_FLOAT_NEAR(context, game->player.current_eye_height,
        TEST_GURNEY_MOBILITY_HIDE_EYE, TEST_GURNEY_MOBILITY_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, game->player.position.x,
        game->hospital.prop_instances[FPS_U32_ZERO].position.x, TEST_GURNEY_MOBILITY_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, game->player.position.z,
        game->hospital.prop_instances[FPS_U32_ZERO].position.z, TEST_GURNEY_MOBILITY_EPSILON);
    TEST_CHECK_U32_EQ(context, game->interaction.current_focus.action_kind, FPS_INTERACT_ACTION_GURNEY_STAND);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_invalid(TestCaseContext *context)
{
    FpsGurneyMobility state = {0};
    TEST_CHECK_RESULT(context, fps_gurney_mobility_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gurney_mobility_step(&state, NULL, NULL, NAN, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_gurney_mobility_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_GURNEY_MOBILITY_FLOW, test_flow},
        {TEST_GURNEY_MOBILITY_HOLD_FLOW, test_hold_through_game_update},
        {TEST_GURNEY_MOBILITY_INVALID, test_invalid}
    };
    const TestSuiteDesc suite = {TEST_GURNEY_MOBILITY_SUITE, cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
