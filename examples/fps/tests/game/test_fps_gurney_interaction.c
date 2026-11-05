#include "game/test_fps_gurney_interaction.h"
#include "game/test_fps_gurney_interaction_defs.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_gpu_draw.h"
#include "game/fps_gurney_interaction.h"
#include "game/fps_hud_texts_defs.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_scene_bindings.h"
#include "math/scalar_ops.h"

static void setup_room0_gurney(FpsHospital *hospital)
{
    hospital->prop_instance_count = FPS_U32_ONE;
    FpsHospitalPropInstance g = {0};
    g.room_index = TEST_GURNEY_ROOM_0;
    g.model_kind = FPS_HOSPITAL_PROP_GURNEY;
    g.role_id = FPS_INTERACTABLE_ROLE_GURNEY;
    g.position = vec3_create(TEST_GURNEY_POS_X, FPS_F32_ZERO, TEST_GURNEY_POS_Z);
    g.yaw_degrees = TEST_GURNEY_YAW_DEG;
    g.scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    g.dimensions = vec3_create(TEST_GURNEY_DIM_X, TEST_GURNEY_DIM_Y, TEST_GURNEY_DIM_Z);
    g.generation = TEST_GURNEY_GEN_1;
    hospital->prop_instances[INDEX_FIRST] = g;
}

static void test_gurney_rejects_invalid_and_out_of_reach(TestCaseContext *context)
{
    FpsGurneyProfile prof = {0};
    FpsGurneyInteraction gurney = {0};
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    bool accepted = false;

    TEST_CHECK_RESULT(context, fps_gurney_profile_default(NULL, FPS_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gurney_profile_default(&prof, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gurney_interaction_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gurney_interaction_init(&gurney));
    TEST_CHECK_FALSE(context, fps_gurney_check_exit_clear(NULL, FPS_U32_ZERO, NULL, FPS_U32_ZERO, vec3_zero(), FPS_F32_HALF));
    TEST_CHECK_RESULT(context, fps_gurney_interaction_start_lie(NULL, &player, &hospital, FPS_U32_ZERO, TEST_GURNEY_GEN_1, &accepted), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gurney_interaction_request_stand(NULL, &player, &hospital, NULL, FPS_U32_ZERO, &accepted), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gurney_interaction_apply_look(NULL, &player, FPS_F32_ZERO, FPS_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gurney_interaction_step(NULL, &player, &hospital, NULL, FPS_U32_ZERO, false, false, TEST_GURNEY_DT_TICK, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    setup_room0_gurney(&hospital);
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(TEST_GURNEY_POS_X, FPS_F32_ZERO, TEST_GURNEY_PLAYER_FAR_Z)));
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(&gurney, &player, &hospital, FPS_U32_ZERO, TEST_GURNEY_GEN_1, &accepted));
    TEST_CHECK_FALSE(context, accepted);
    TEST_CHECK_U32_EQ(context, (uint32_t)gurney.last_reason, (uint32_t)FPS_INTERACT_REASON_OUT_OF_REACH);
}

static void test_gurney_occupancy_isolation_and_los_guard(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer p1 = {0}, p2 = {0};
    FpsGurneyInteraction g1 = {0}, g2 = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    setup_room0_gurney(&hospital);
    TEST_CHECK_OK(context, fps_player_init(&p1, vec3_create(TEST_GURNEY_PLAYER_NEAR_X, FPS_F32_ZERO, TEST_GURNEY_PLAYER_NEAR_Z)));
    TEST_CHECK_OK(context, fps_player_init(&p2, vec3_create(-TEST_GURNEY_PLAYER_NEAR_X, FPS_F32_ZERO, TEST_GURNEY_PLAYER_NEAR_Z)));
    TEST_CHECK_OK(context, fps_gurney_interaction_init(&g1));
    TEST_CHECK_OK(context, fps_gurney_interaction_init(&g2));

    bool acc1 = false, acc2 = false;
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(&g1, &p1, &hospital, FPS_U32_ZERO, TEST_GURNEY_GEN_1, &acc1));
    TEST_CHECK_TRUE(context, acc1);
    TEST_CHECK_TRUE(context, hospital.prop_instances[INDEX_FIRST].is_occupied);
    TEST_CHECK_U32_EQ(context, hospital.prop_instances[INDEX_FIRST].occupant_generation, TEST_GURNEY_GEN_1);

    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(&g2, &p2, &hospital, FPS_U32_ZERO, TEST_GURNEY_GEN_2, &acc2));
    TEST_CHECK_FALSE(context, acc2);
    TEST_CHECK_U32_EQ(context, (uint32_t)g2.last_reason, (uint32_t)FPS_INTERACT_REASON_OCCUPIED);

    fps_gurney_interaction_release(&g1, &p1, &hospital, true);
    TEST_CHECK_FALSE(context, hospital.prop_instances[INDEX_FIRST].is_occupied);

    hospital.prop_instance_count = FPS_U32_TWO;
    FpsHospitalPropInstance wall_prop = hospital.prop_instances[INDEX_FIRST];
    wall_prop.model_kind = FPS_HOSPITAL_PROP_VENDING;
    wall_prop.role_id = FPS_INTERACTABLE_ROLE_VENDING;
    wall_prop.position = vec3_create(TEST_GURNEY_OCCLUDER_X, FPS_F32_ZERO, TEST_GURNEY_POS_Z);
    wall_prop.dimensions = vec3_create(FPS_F32_ONE, FPS_ROOM_EXTENTS_Y, FPS_ROOM_EXTENTS_Z);
    hospital.prop_instances[FPS_U32_ONE] = wall_prop;
    g1.profile.max_reach_distance = FPS_ROOM_EXTENTS_X;
    p1.position = vec3_create(TEST_GURNEY_PLAYER_BEHIND_X, FPS_F32_ZERO, TEST_GURNEY_POS_Z);
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(&g1, &p1, &hospital, FPS_U32_ZERO, TEST_GURNEY_GEN_1, &acc1));
    TEST_CHECK_FALSE(context, acc1);
    TEST_CHECK_U32_EQ(context, (uint32_t)g1.last_reason, (uint32_t)FPS_INTERACT_REASON_OCCLUDED);
}

static void test_gurney_phases_look_and_snapshot(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    setup_room0_gurney(&game->hospital);
    FpsHospitalPropInstance *scene_g = &game->hospital.prop_instances[INDEX_FIRST];
    scene_g->dimensions = vec3_create(FPS_GURNEY_DEFAULT_DIM_X, FPS_GURNEY_DEFAULT_DIM_Y, FPS_GURNEY_DEFAULT_DIM_Z);
    scene_g->has_gurney_profile = true;
    scene_g->entry_offset = vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO);
    scene_g->lying_offset = vec3_create(FPS_F32_ZERO, FPS_GURNEY_LYING_EYE_Y, FPS_F32_ZERO);
    scene_g->exit_offset_primary = vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO);
    scene_g->exit_offset_secondary = vec3_create(FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO);
    game->player.position = vec3_create(TEST_GURNEY_PLAYER_NEAR_X, FPS_F32_ZERO, TEST_GURNEY_PLAYER_NEAR_Z);
    game->player.yaw_degrees = FPS_GURNEY_HALF_TURN_DEG * FPS_F32_HALF;
    uint32_t st_ev = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_player_set_stance(&game->player, FPS_STANCE_CROUCH, &st_ev));
    float saved_crouch_eye = game->player.current_eye_height;

    bool accepted = false;
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(
        &game->interaction.gurney, &game->player, &game->hospital, FPS_U32_ZERO, game->session_generation, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    game->interaction.is_lying_on_gurney = true;
    game->interaction.occupied_gurney_index = FPS_U32_ZERO;
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_APPROACH);

    for (uint32_t i = FPS_U32_ZERO; i < TEST_GURNEY_STEP_LIMIT; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_gurney_interaction_step(
            &game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_DT_TICK, &ev));
    }
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_LYING);
    TEST_CHECK_TRUE(context, fabsf(game->player.current_eye_height - FPS_GURNEY_LYING_EYE_Y) <= MATH_EPSILON_F32);
    TEST_CHECK_TRUE(context, fabsf(game->interaction.gurney.viewmodel_lower_weight - FPS_F32_ONE) <= MATH_EPSILON_F32);

    TEST_CHECK_OK(context, fps_gurney_interaction_apply_look(
        &game->interaction.gurney, &game->player, TEST_GURNEY_YAW_LARGE, TEST_GURNEY_PITCH_LARGE));
    TEST_CHECK_TRUE(context, fabsf(game->player.yaw_degrees) <= FPS_GURNEY_MAX_YAW_DELTA_DEG + MATH_EPSILON_F32);
    TEST_CHECK_TRUE(context, game->player.pitch_degrees <= FPS_GURNEY_MAX_PITCH_DEG_CLAMP + MATH_EPSILON_F32);

    FpsRenderSnapshot snap = {0};
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &snap));
    TEST_CHECK_U32_EQ(context, snap.gurney_phase, (uint32_t)FPS_GURNEY_PHASE_LYING);
    TEST_CHECK_TRUE(context, fabsf(snap.viewmodel_lower_weight - FPS_F32_ONE) <= MATH_EPSILON_F32);

    TEST_CHECK_OK(context, fps_gurney_interaction_request_stand(
        &game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_RISING);
    for (uint32_t i = FPS_U32_ZERO; i < TEST_GURNEY_STEP_LIMIT; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_gurney_interaction_step(
            &game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_DT_TICK, &ev));
    }
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_STANDING);
    TEST_CHECK_U32_EQ(context, (uint32_t)game->player.stance, (uint32_t)FPS_STANCE_CROUCH);
    TEST_CHECK_TRUE(context, fabsf(game->player.current_eye_height - saved_crouch_eye) <= MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_gurney_both_exits_blocked_then_cleared(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    setup_room0_gurney(&game->hospital);
    game->player.position = vec3_create(TEST_GURNEY_PLAYER_NEAR_X, FPS_F32_ZERO, TEST_GURNEY_PLAYER_NEAR_Z);
    game->player.yaw_degrees = FPS_GURNEY_HALF_TURN_DEG * FPS_F32_HALF;

    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, FPS_F32_ONE, NULL));
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, false, FPS_F32_ONE, NULL));
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_LYING);

    game->monster_count = FPS_U32_TWO;
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[INDEX_FIRST], FPS_MONSTER_ZOMBIE,
        vec3_create(FPS_GURNEY_EXIT_LEFT_X, FPS_F32_ZERO, TEST_GURNEY_MONSTER_NEAR_Z), FPS_F32_ONE));
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[FPS_U32_ONE], FPS_MONSTER_ZOMBIE,
        vec3_create(FPS_GURNEY_EXIT_RIGHT_X, FPS_F32_ZERO, TEST_GURNEY_MONSTER_NEAR_Z), FPS_F32_ONE));

    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, TEST_GURNEY_DT_TICK, NULL));
    TEST_CHECK_TRUE(context, game->interaction.is_lying_on_gurney);
    TEST_CHECK_TRUE(context, game->interaction.gurney.exit_blocked);
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.last_reason, (uint32_t)FPS_INTERACT_REASON_EXIT_BLOCKED);
    TEST_CHECK_I64_EQ(context, (int64_t)strcmp(game->interaction.tooltip.action_label, FPS_LOCALE_KEY_ACT_GURNEY_BLOCKED), (int64_t)I32_ZERO);

    game->monsters[FPS_U32_ONE].is_active = false;
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, false, TEST_GURNEY_DT_TICK, NULL));
    TEST_CHECK_OK(context, fps_interaction_state_step(&game->interaction, game, true, FPS_F32_ONE, NULL));
    TEST_CHECK_FALSE(context, game->interaction.is_lying_on_gurney);
    TEST_CHECK_FALSE(context, game->hospital.prop_instances[INDEX_FIRST].is_occupied);
    TEST_CHECK_TRUE(context, fabsf(game->player.position.x - FPS_GURNEY_EXIT_RIGHT_X) <= MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_gurney_damage_pause_and_reset(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    setup_room0_gurney(&game->hospital);
    game->player.position = vec3_create(TEST_GURNEY_PLAYER_NEAR_X, FPS_F32_ZERO, TEST_GURNEY_PLAYER_NEAR_Z);
    game->player.yaw_degrees = FPS_GURNEY_HALF_TURN_DEG * FPS_F32_HALF;

    bool accepted = false;
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(
        &game->interaction.gurney, &game->player, &game->hospital, FPS_U32_ZERO, game->session_generation, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    float timer_before = game->interaction.gurney.phase_timer;
    uint32_t ev = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_gurney_interaction_step(&game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, true, false, FPS_F32_ONE, &ev));
    TEST_CHECK_TRUE(context, fabsf(game->interaction.gurney.phase_timer - timer_before) <= MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_gurney_interaction_step(&game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, true, TEST_GURNEY_DT_TICK, &ev));
    TEST_CHECK_FALSE(context, fps_gurney_interaction_is_active(&game->interaction.gurney));
    TEST_CHECK_FALSE(context, game->hospital.prop_instances[INDEX_FIRST].is_occupied);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_gurney_rotated_scaled_and_mid_rise_blocking(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    setup_room0_gurney(&game->hospital);
    FpsHospitalPropInstance *g = &game->hospital.prop_instances[INDEX_FIRST];
    g->yaw_degrees = TEST_GURNEY_ROTATED_YAW_DEG;
    g->scale = vec3_create(TEST_GURNEY_SCALE_FACTOR, TEST_GURNEY_SCALE_FACTOR, TEST_GURNEY_SCALE_FACTOR);
    game->player.position = vec3_create(TEST_GURNEY_POS_X, FPS_F32_ZERO, TEST_GURNEY_POS_Z - TEST_GURNEY_SCALE_FACTOR);
    game->player.yaw_degrees = TEST_GURNEY_ROTATED_YAW_DEG;
    bool accepted = false;
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(
        &game->interaction.gurney, &game->player, &game->hospital, FPS_U32_ZERO, game->session_generation, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    for (uint32_t i = FPS_U32_ZERO; i < TEST_GURNEY_STEP_LIMIT; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_gurney_interaction_step(
            &game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_DT_TICK, &ev));
    }
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_LYING);
    TEST_CHECK_TRUE(context, fabsf(game->player.current_eye_height - FPS_GURNEY_LYING_EYE_Y * TEST_GURNEY_SCALE_FACTOR) <= MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_gurney_interaction_request_stand(
        &game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_RISING);
    game->monster_count = FPS_U32_TWO;
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[INDEX_FIRST], FPS_MONSTER_ZOMBIE, game->interaction.gurney.transition_target_pos, FPS_F32_ONE));
    Vec3 alt_pos = vec3_create(TEST_GURNEY_POS_X, FPS_F32_ZERO, FPS_F32_TWO * TEST_GURNEY_POS_Z - game->interaction.gurney.transition_target_pos.z);
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[FPS_U32_ONE], FPS_MONSTER_ZOMBIE, alt_pos, FPS_F32_ONE));
    for (uint32_t i = FPS_U32_ZERO; i < TEST_GURNEY_STEP_LIMIT; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_gurney_interaction_step(
            &game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_DT_TICK, &ev));
    }
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.phase, (uint32_t)FPS_GURNEY_PHASE_LYING);
    TEST_CHECK_TRUE(context, game->interaction.gurney.exit_blocked);
    TEST_CHECK_U32_EQ(context, (uint32_t)game->interaction.gurney.last_reason, (uint32_t)FPS_INTERACT_REASON_EXIT_BLOCKED);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_gurney_authoritative_camera_and_ui_parity(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    setup_room0_gurney(&game->hospital);
    game->player.position = vec3_create(TEST_GURNEY_PLAYER_NEAR_X, FPS_F32_ZERO, TEST_GURNEY_PLAYER_NEAR_Z);
    game->player.yaw_degrees = FPS_GURNEY_HALF_TURN_DEG * FPS_F32_HALF;
    FpsRenderSnapshot snap_stand = {0};
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &snap_stand));
    FpsRenderSettings settings = {.fov_degrees = TEST_GURNEY_FOV_DEG, .near_plane = TEST_GURNEY_NEAR_PLANE, .far_plane = TEST_GURNEY_FAR_PLANE};
    Mat4 m_stand = fps_gpu_camera_matrix_snapshot(&snap_stand, TEST_GURNEY_ASPECT, &settings, FPS_F32_ZERO, FPS_F32_ZERO);
    Mat4 m_player = fps_gpu_camera_matrix_recoil(&snap_stand.player, TEST_GURNEY_ASPECT, &settings, FPS_F32_ZERO, FPS_F32_ZERO);
    for (size_t i = SIZE_ZERO; i < TEST_MAT4_ELEMENT_COUNT; i += SIZE_ONE) {
        TEST_CHECK_TRUE(context, fabsf(m_stand.m[i] - m_player.m[i]) <= TEST_GURNEY_PARITY_EPSILON);
    }
    bool accepted = false;
    TEST_CHECK_OK(context, fps_gurney_interaction_start_lie(
        &game->interaction.gurney, &game->player, &game->hospital, FPS_U32_ZERO, game->session_generation, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    uint32_t ev = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_gurney_interaction_step(
        &game->interaction.gurney, &game->player, &game->hospital, game->monsters, game->monster_count, false, false, TEST_GURNEY_DT_TICK * FPS_F32_TWO, &ev));
    FpsRenderSnapshot snap_trans = {0};
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &snap_trans));
    TEST_CHECK_TRUE(context, snap_trans.gurney_phase != (uint32_t)FPS_GURNEY_PHASE_STANDING);
    TEST_CHECK_TRUE(context, quat_length_sq(snap_trans.camera_orientation) > FPS_F32_HALF);
    Mat4 m_snap = fps_gpu_camera_matrix_snapshot(&snap_trans, TEST_GURNEY_ASPECT, &settings, FPS_F32_ZERO, FPS_F32_ZERO);
    Vec3 eye = snap_trans.player.position;
    eye.y += snap_trans.player.current_eye_height;
    Mat4 m_from_pose = fps_gpu_camera_matrix_from_pose(eye, snap_trans.camera_orientation, TEST_GURNEY_ASPECT, &settings, FPS_F32_ZERO, FPS_F32_ZERO);
    for (size_t i = SIZE_ZERO; i < TEST_MAT4_ELEMENT_COUNT; i += SIZE_ONE) {
        TEST_CHECK_TRUE(context, fabsf(m_snap.m[i] - m_from_pose.m[i]) <= TEST_GURNEY_PARITY_EPSILON);
    }
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_gurney_interaction_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_GURNEY_CASE_INVALID, test_gurney_rejects_invalid_and_out_of_reach},
        {TEST_FPS_GURNEY_CASE_OCCUPANCY, test_gurney_occupancy_isolation_and_los_guard},
        {TEST_FPS_GURNEY_CASE_PHASES, test_gurney_phases_look_and_snapshot},
        {TEST_FPS_GURNEY_CASE_EXITS, test_gurney_both_exits_blocked_then_cleared},
        {TEST_FPS_GURNEY_CASE_DAMAGE_RESET, test_gurney_damage_pause_and_reset},
        {TEST_FPS_GURNEY_CASE_ROTATED_SCALE, test_gurney_rotated_scaled_and_mid_rise_blocking},
        {TEST_FPS_GURNEY_CASE_CAMERA_PARITY, test_gurney_authoritative_camera_and_ui_parity}
    };
    TestSuiteDesc suite = {TEST_FPS_GURNEY_SUITE_NAME, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
