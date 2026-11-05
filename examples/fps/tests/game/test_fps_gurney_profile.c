#include "game/test_fps_gurney_profile.h"
#include <math.h>
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_gurney_interaction.h"
#include "game/fps_gurney_profile.h"
#include "game/fps_hospital.h"
#include "game/fps_monster.h"
#include "game/fps_player.h"
#include "game/fps_scene_bindings.h"
#include "game/test_fps_gurney_profile_defs.h"
#include "math/mat4.h"
#include "math/math_defs.h"
#include "math/scalar_ops.h"

static void test_tuning(TestCaseContext *context)
{
    FpsGurneyTuning tuning = {
        TEST_FPS_GURNEY_PROFILE_APPROACH,
        TEST_FPS_GURNEY_PROFILE_LOWER,
        TEST_FPS_GURNEY_PROFILE_RISE
    };
    FpsGurneyInteraction state = {0};
    TEST_CHECK_OK(context, fps_gurney_interaction_init_with_tuning(&state, &tuning));
    TEST_CHECK_FLOAT_NEAR(context, state.profile.approach_duration, TEST_FPS_GURNEY_PROFILE_APPROACH, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, state.profile.lowering_duration, TEST_FPS_GURNEY_PROFILE_LOWER, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, state.profile.rising_duration, TEST_FPS_GURNEY_PROFILE_RISE, MATH_EPSILON_F32);
    TEST_CHECK_RESULT(context, fps_gurney_interaction_init_with_tuning(NULL, &tuning), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_authored_sockets(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->hospital.prop_instance_count = FPS_U32_ONE;
    FpsHospitalPropInstance *g = &game->hospital.prop_instances[INDEX_FIRST];
    *g = (FpsHospitalPropInstance){0};
    g->room_index = FPS_U32_ZERO;
    g->model_kind = FPS_HOSPITAL_PROP_GURNEY;
    g->role_id = FPS_INTERACTABLE_ROLE_GURNEY;
    g->position = vec3_create(TEST_GURNEY_TRS_POS_X, FPS_F32_ZERO, TEST_GURNEY_TRS_POS_Z);
    g->yaw_degrees = TEST_GURNEY_TRS_YAW_DEG;
    g->scale = vec3_create(TEST_GURNEY_TRS_SCALE_X, TEST_GURNEY_TRS_SCALE_Y, TEST_GURNEY_TRS_SCALE_Z);
    g->has_gurney_profile = true;
    g->entry_offset = vec3_create(TEST_GURNEY_TRS_ENTRY_X, TEST_GURNEY_TRS_ENTRY_Y, TEST_GURNEY_TRS_ENTRY_Z);
    g->lying_offset = vec3_create(TEST_GURNEY_TRS_LYING_X, TEST_GURNEY_TRS_LYING_Y, TEST_GURNEY_TRS_LYING_Z);
    g->exit_offset_primary = vec3_create(TEST_GURNEY_TRS_EXIT0_X, FPS_F32_ZERO, FPS_F32_ZERO);
    g->exit_offset_secondary = vec3_create(TEST_GURNEY_TRS_EXIT1_X, FPS_F32_ZERO, FPS_F32_ZERO);
    g->look_yaw_deg = TEST_GURNEY_TRS_LOOK_YAW;
    g->generation = FPS_U32_ONE;

    Mat4 tf = mat4_from_trs(g->position, quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(g->yaw_degrees), FPS_F32_ZERO), g->scale);
    Vec3 expected_entry = mat4_transform_vec3(tf, g->entry_offset);
    Vec3 expected_lie = mat4_transform_vec3(tf, vec3_create(g->lying_offset.x, FPS_F32_ZERO, g->lying_offset.z));

    game->player.position = vec3_create(TEST_GURNEY_TRS_POS_X, FPS_F32_ZERO, TEST_GURNEY_TRS_POS_Z);
    bool accepted = false;
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(&game->interaction.gurney, &game->player, &game->hospital, FPS_U32_ZERO, FPS_U32_ONE, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_FLOAT_NEAR(context, game->interaction.gurney.profile.look_yaw_deg, TEST_GURNEY_TRS_LOOK_YAW, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->interaction.gurney.transition_target_pos.x, expected_entry.x, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->interaction.gurney.transition_target_pos.y, expected_entry.y, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->interaction.gurney.transition_target_pos.z, expected_entry.z, MATH_EPSILON_F32);

    for (uint32_t i = FPS_U32_ZERO; i < 40; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_gurney_interaction_step(&game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_TRS_STEP_DT, &ev));
    }
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_LYING);
    TEST_CHECK_FLOAT_NEAR(context, game->player.position.x, expected_lie.x, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->player.position.z, expected_lie.z, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->player.current_eye_height, g->lying_offset.y * g->scale.y, MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_rising_dual_exits_block(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->hospital.prop_instance_count = FPS_U32_ONE;
    FpsHospitalPropInstance *g = &game->hospital.prop_instances[INDEX_FIRST];
    *g = (FpsHospitalPropInstance){0};
    g->room_index = FPS_U32_ZERO;
    g->model_kind = FPS_HOSPITAL_PROP_GURNEY;
    g->role_id = FPS_INTERACTABLE_ROLE_GURNEY;
    g->position = vec3_create(TEST_GURNEY_TRS_POS_X, FPS_F32_ZERO, TEST_GURNEY_TRS_POS_Z);
    g->yaw_degrees = FPS_F32_ZERO;
    g->scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    g->has_gurney_profile = true;
    g->entry_offset = vec3_create(-FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO);
    g->lying_offset = vec3_create(FPS_F32_ZERO, FPS_F32_HALF, FPS_F32_ZERO);
    g->exit_offset_primary = vec3_create(-FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO);
    g->exit_offset_secondary = vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO);
    g->generation = FPS_U32_ONE;

    game->player.position = vec3_create(TEST_GURNEY_TRS_POS_X - FPS_F32_ONE, FPS_F32_ZERO, TEST_GURNEY_TRS_POS_Z);
    bool accepted = false;
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(&game->interaction.gurney, &game->player, &game->hospital, FPS_U32_ZERO, FPS_U32_ONE, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    for (uint32_t i = FPS_U32_ZERO; i < 40; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_gurney_interaction_step(&game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_TRS_STEP_DT, &ev));
    }
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_LYING);

    TEST_CHECK_OK(context, fps_gurney_interaction_request_stand(&game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_RISING);

    game->monster_count = FPS_U32_TWO;
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[INDEX_FIRST], FPS_MONSTER_ZOMBIE, vec3_create(TEST_GURNEY_TRS_POS_X - FPS_F32_ONE, FPS_F32_ZERO, TEST_GURNEY_TRS_POS_Z), FPS_F32_ONE));
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[FPS_U32_ONE], FPS_MONSTER_ZOMBIE, vec3_create(TEST_GURNEY_TRS_POS_X + FPS_F32_ONE, FPS_F32_ZERO, TEST_GURNEY_TRS_POS_Z), FPS_F32_ONE));

    for (uint32_t i = FPS_U32_ZERO; i < 20; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_gurney_interaction_step(&game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_TRS_STEP_DT, &ev));
    }
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_LYING);
    TEST_CHECK_TRUE(context, game->interaction.gurney.exit_blocked);
    TEST_CHECK_FLOAT_NEAR(context, game->player.position.x, TEST_GURNEY_TRS_POS_X, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->player.position.z, TEST_GURNEY_TRS_POS_Z, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, game->interaction.gurney.viewmodel_lower_weight, FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static const TestCaseDesc CASES[] = {
    {TEST_FPS_GURNEY_PROFILE_CASE_TUNING, test_tuning},
    {TEST_FPS_GURNEY_PROFILE_CASE_SOCKETS, test_authored_sockets},
    {TEST_FPS_GURNEY_PROFILE_CASE_RISING_BLOCK, test_rising_dual_exits_block}
};

void test_fps_gurney_profile_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_GURNEY_PROFILE_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
